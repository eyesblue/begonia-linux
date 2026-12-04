// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2026 Roman Vivchar <rva333@protonmail.com>
 *
 * Based on drivers/thermal/mediatek/auxadc_thermal.c
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/cleanup.h>
#include <linux/err.h>
#include <linux/iio/consumer.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/nvmem-consumer.h>
#include <linux/platform_device.h>
#include <linux/property.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/thermal.h>
#include <linux/units.h>

#include <linux/mfd/mt6323/registers.h>

#define MAX_SENSORS			4

#define MT6323_TEMP_MIN			(-20 * MILLIDEGREE_PER_DEGREE)
#define MT6323_TEMP_MAX			(50 * MILLIDEGREE_PER_DEGREE)

/* Layout of the fuses providing the calibration data */
#define CALIB_BUF0_VTS_MASK		GENMASK(15, 8)
#define CALIB_BUF0_DEGC_CALI_MASK	GENMASK(7, 2)
#define CALIB_BUF0_ADC_CALI_EN_MASK	BIT(1)

#define CALIB_BUF1_ID_20_MASK		BIT(14)
#define CALIB_BUF1_ID_10_MASK		BIT(12)
#define CALIB_BUF1_O_SLOPE_20_HI	GENMASK(13, 11)
#define CALIB_BUF1_O_SLOPE_20_LO	GENMASK(8, 6)
#define CALIB_BUF1_O_SLOPE_10_MASK	GENMASK(11, 6)
#define CALIB_BUF1_O_SLOPE_SIGN_MASK	BIT(5)
#define CALIB_BUF1_VTS_MASK		GENMASK(4, 0)

#define MT6323_CALIBRATION		171
#define MT6323_ADC_VOLTAGE_RANGE	1800
#define MT6323_ADC_RESOLUTION		32768
#define MT6323_ADC_VBE_OFFSET		9102

#define MT6323_DEFAULT_VTS		3698
#define MT6323_DEFAULT_DEGC_CALI	50
#define MT6323_DEFAULT_SLOPE		0
#define MT6323_DEFAULT_SLOPE_SIGN	0

/*
 * MT6359: the calibration fuses are mirrored into AUXADC_DIG_3_ELR8..12,
 * layout and formula from the vendor mt6785 mtk_pmic_efuse.c.
 */
#define MT6359_TEMP_MIN			(-50 * MILLIDEGREE_PER_DEGREE)
#define MT6359_TEMP_MAX			(150 * MILLIDEGREE_PER_DEGREE)

#define MT6359_AUXADC_DIG_3_ELR8	0x11e8
#define MT6359_AUXADC_DIG_3_ELR9	0x11ea

#define MT6359_CALIB_ID_MASK		BIT(0)
#define MT6359_CALIB_O_SLOPE_MASK	GENMASK(6, 1)
#define MT6359_CALIB_O_SLOPE_SIGN_MASK	BIT(7)
#define MT6359_CALIB_DEGC_CALI_MASK	GENMASK(13, 8)
#define MT6359_CALIB_ADC_CALI_EN_MASK	BIT(14)
#define MT6359_CALIB_VTS_MASK		GENMASK(12, 0)

#define MT6359_ADC_VOLTAGE_RANGE	1800
#define MT6359_ADC_RESOLUTION		4096

#define MT6359_DEFAULT_VTS		1600
#define MT6359_DEFAULT_DEGC_CALI	50
#define MT6359_FALLBACK_DEGC_CALI	53

struct mtk_pmic_thermal;

struct mtk_thermal_data {
	const char *const *sensors;
	s32 num_sensors;

	int temp_min;
	int temp_max;

	int (*extract_efuse)(struct mtk_pmic_thermal *mt, u16 *buf);
	/* read calibration from PMIC registers instead of an nvmem cell */
	int (*read_calib)(struct mtk_pmic_thermal *mt);
	void (*precalc)(struct mtk_pmic_thermal *mt, s32 vts, s32 degc_cali,
			s32 o_slope, s32 o_slope_sign);
};

struct mtk_pmic_sensor {
	struct mtk_pmic_thermal *mt;
	struct iio_channel *adc_channel;
	struct thermal_zone_device *tzdev;

	int id;

	s32 t_slope1;
	s32 t_slope2;
	s32 t_intercept;
};

struct mtk_pmic_thermal {
	struct device *dev;
	struct regmap *regmap;
	const struct mtk_thermal_data *data;

	struct mtk_pmic_sensor sensors[MAX_SENSORS];
};

static bool mtk_pmic_thermal_temp_is_valid(struct mtk_pmic_thermal *mt,
					   int temp)
{
	return (temp >= mt->data->temp_min) && (temp <= mt->data->temp_max);
}

static int mtk_pmic_read_temp(struct thermal_zone_device *tz, int *temperature)
{
	struct mtk_pmic_sensor *sensor = thermal_zone_device_priv(tz);
	int ret, raw, temp;

	ret = iio_read_channel_processed(sensor->adc_channel, &raw);
	if (ret < 0) {
		dev_err(sensor->mt->dev, "failed to read iio channel: %d\n",
			ret);
		return ret;
	}

	/*
	 *                 slope1 * V
	 * t = Intercept + ----------
	 *                   slope2
	 */
	temp = sensor->t_intercept +
	       (sensor->t_slope1 * raw) / sensor->t_slope2;

	if (!mtk_pmic_thermal_temp_is_valid(sensor->mt, temp))
		return -EINVAL;

	*temperature = temp;
	return 0;
}

static const struct thermal_zone_device_ops mtk_pmic_thermal_ops = {
	.get_temp = mtk_pmic_read_temp,
};

static void mtk_pmic_thermal_precalc_mt6323(struct mtk_pmic_thermal *mt,
					    s32 vts, s32 degc_cali, s32 o_slope,
					    s32 o_slope_sign)
{
	struct mtk_pmic_sensor *sensor = &mt->sensors[0];
	s32 vbe_t;

	sensor->t_slope1 = 100 * MILLIDEGREE_PER_DEGREE;

	/*
	 * Temperature coefficient. The o_slope is a trim value applied to
	 * the base calibration
	 */
	if (o_slope_sign == 0)
		sensor->t_slope2 = -(MT6323_CALIBRATION + o_slope);
	else
		sensor->t_slope2 = -(MT6323_CALIBRATION - o_slope);

	/*
	 *                 (Vraw + offset) * Vref
	 * Vbe (mV) = -1 * ---------------------- * 1000
	 *                      adc_resolution
	 */
	vbe_t = (vts + MT6323_ADC_VBE_OFFSET) * MT6323_ADC_VOLTAGE_RANGE;
	vbe_t = -1 * (vbe_t / MT6323_ADC_RESOLUTION) * MILLIDEGREE_PER_DEGREE;

	/* Intercept adjusts minimal temperature margin with degc_cali offset */
	sensor->t_intercept = vbe_t * 100 / sensor->t_slope2;
	sensor->t_intercept += degc_cali * MILLIDEGREE_PER_DEGREE / 2;
}

/*
 * MT6359 has one calibrated VTS per sensor (chip, vcore, vproc, vgpu) in
 * consecutive registers and a per-sensor slope factor.  The vendor kernel
 * computes, in m°C with V in mV:
 *
 *   slope2    = -(factor +/- o_slope)
 *   intercept = -Vbe(vts) * 1000 / -(factor +/- o_slope * 10)
 *               + degc_cali * 500
 *   t         = intercept + 1000000 * V / slope2
 */
static const s32 mt6359_slope_factor[] = { 1681, 1863, 1863, 1863 };

static void mtk_pmic_thermal_calc_mt6359(struct mtk_pmic_sensor *sensor,
					 s32 factor, s32 vts, s32 degc_cali,
					 s32 o_slope, s32 o_slope_sign)
{
	s32 vbe_t, div;

	sensor->t_slope1 = 100 * MILLIDEGREE_PER_DEGREE * 10;
	if (o_slope_sign == 0) {
		sensor->t_slope2 = -(factor + o_slope);
		div = -(factor + o_slope * 10);
	} else {
		sensor->t_slope2 = -(factor - o_slope);
		div = -(factor - o_slope * 10);
	}

	vbe_t = vts * MT6359_ADC_VOLTAGE_RANGE / MT6359_ADC_RESOLUTION;
	vbe_t = -vbe_t * MILLIDEGREE_PER_DEGREE;

	sensor->t_intercept = vbe_t * 1000 / div;
	sensor->t_intercept += degc_cali * MILLIDEGREE_PER_DEGREE / 2;
}

static int mtk_pmic_thermal_read_calib_mt6359(struct mtk_pmic_thermal *mt)
{
	s32 degc_cali, o_slope, o_slope_sign;
	unsigned int cfg, vts;
	int ret, i;

	ret = regmap_read(mt->regmap, MT6359_AUXADC_DIG_3_ELR8, &cfg);
	if (ret)
		return ret;

	if (FIELD_GET(MT6359_CALIB_ADC_CALI_EN_MASK, cfg)) {
		degc_cali = FIELD_GET(MT6359_CALIB_DEGC_CALI_MASK, cfg);
		o_slope_sign = FIELD_GET(MT6359_CALIB_O_SLOPE_SIGN_MASK, cfg);
		o_slope = FIELD_GET(MT6359_CALIB_ID_MASK, cfg) ?
			  FIELD_GET(MT6359_CALIB_O_SLOPE_MASK, cfg) : 0;
	} else {
		dev_info(mt->dev, "device not calibrated, using default values\n");
		degc_cali = MT6359_DEFAULT_DEGC_CALI;
		o_slope_sign = 0;
		o_slope = 0;
	}

	if (degc_cali < 38 || degc_cali > 60)
		degc_cali = MT6359_FALLBACK_DEGC_CALI;

	for (i = 0; i < mt->data->num_sensors; i++) {
		if (FIELD_GET(MT6359_CALIB_ADC_CALI_EN_MASK, cfg)) {
			ret = regmap_read(mt->regmap,
					  MT6359_AUXADC_DIG_3_ELR9 + 2 * i, &vts);
			if (ret)
				return ret;
			vts = FIELD_GET(MT6359_CALIB_VTS_MASK, vts);
		} else {
			vts = MT6359_DEFAULT_VTS;
		}

		mtk_pmic_thermal_calc_mt6359(&mt->sensors[i],
					     mt6359_slope_factor[i], vts,
					     degc_cali, o_slope, o_slope_sign);
	}

	return 0;
}

static int mtk_pmic_thermal_extract_efuse_mt6323(struct mtk_pmic_thermal *mt,
						 u16 *buf)
{
	u32 reg;
	s32 vts, degc_cali, o_slope, o_slope_sign, id;
	int ret;

	if (!FIELD_GET(CALIB_BUF0_ADC_CALI_EN_MASK, buf[0]))
		return -EINVAL;

	/* Voltage offset */
	vts = (FIELD_GET(CALIB_BUF1_VTS_MASK, buf[1]) << 8) |
	      FIELD_GET(CALIB_BUF0_VTS_MASK, buf[0]);

	/* Reference temperature for the vts */
	degc_cali = FIELD_GET(CALIB_BUF0_DEGC_CALI_MASK, buf[0]);

	o_slope_sign = FIELD_GET(CALIB_BUF1_O_SLOPE_SIGN_MASK, buf[1]);

	ret = regmap_read(mt->regmap, MT6323_CID, &reg);
	if (ret) {
		dev_err(mt->dev, "failed to read chip id\n");
		return ret;
	}

	if (reg == 0x1023) {
		o_slope = FIELD_GET(CALIB_BUF1_O_SLOPE_10_MASK, buf[1]);
		id = FIELD_GET(CALIB_BUF1_ID_10_MASK, buf[1]);
	} else if (reg == 0x2023) {
		o_slope = (FIELD_GET(CALIB_BUF1_O_SLOPE_20_HI, buf[1]) << 3) |
			  FIELD_GET(CALIB_BUF1_O_SLOPE_20_LO, buf[1]);
		id = FIELD_GET(CALIB_BUF1_ID_20_MASK, buf[1]);
	} else {
		dev_err(mt->dev, "invalid chip id: 0x%x\n", reg);
		return -EINVAL;
	}

	if (id == 0)
		o_slope = 0;

	mt->data->precalc(mt, vts, degc_cali, o_slope, o_slope_sign);

	return 0;
}

static int mtk_pmic_thermal_get_calib_data(struct device *dev,
					   struct mtk_pmic_thermal *mt)
{
	void *buf __free(kfree) = NULL;
	struct nvmem_cell *cell;
	size_t len;
	int ret;

	if (mt->data->read_calib)
		return mt->data->read_calib(mt);

	cell = nvmem_cell_get(dev, NULL);
	if (IS_ERR(cell))
		return PTR_ERR(cell);

	buf = nvmem_cell_read(cell, &len);
	nvmem_cell_put(cell);

	if (IS_ERR(buf)) {
		ret = PTR_ERR(buf);
		buf = NULL;
		return ret;
	}

	if (len < 2 * sizeof(u16)) {
		dev_err(dev, "invalid calibration data length\n");
		return -EINVAL;
	}

	ret = mt->data->extract_efuse(mt, buf);
	if (ret) {
		dev_info(dev, "device not calibrated, using default values\n");
		mt->data->precalc(mt, MT6323_DEFAULT_VTS,
				  MT6323_DEFAULT_DEGC_CALI,
				  MT6323_DEFAULT_SLOPE,
				  MT6323_DEFAULT_SLOPE_SIGN);
	}

	return 0;
}

static int mtk_pmic_thermal_init_sensor(struct mtk_pmic_thermal *mt, int id)
{
	struct mtk_pmic_sensor *sensor = &mt->sensors[id];
	struct device *dev = mt->dev;

	sensor->id = id;
	sensor->mt = mt;

	if (mt->data->num_sensors > 1)
		sensor->adc_channel = devm_iio_channel_get(dev, mt->data->sensors[id]);
	else
		sensor->adc_channel = devm_iio_channel_get(dev, NULL);

	if (IS_ERR(sensor->adc_channel))
		return dev_err_probe(dev, PTR_ERR(sensor->adc_channel),
				     "failed to get channel %s\n",
				     mt->data->sensors[id]);

	sensor->tzdev = devm_thermal_of_zone_register(dev, id, sensor,
						      &mtk_pmic_thermal_ops);
	if (IS_ERR(sensor->tzdev))
		return dev_err_probe(dev, PTR_ERR(sensor->tzdev),
				     "failed to register thermal zone %d\n", id);

	return 0;
}

static int mtk_pmic_thermal_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mtk_pmic_thermal *mt;
	int ret;

	mt = devm_kzalloc(dev, sizeof(*mt), GFP_KERNEL);
	if (!mt)
		return -ENOMEM;

	mt->regmap = dev_get_regmap(dev->parent->parent, NULL);
	if (!mt->regmap)
		return dev_err_probe(dev, -ENODEV, "failed to get regmap");

	mt->dev = dev;
	mt->data = device_get_match_data(dev);
	if (!mt->data)
		return -ENODEV;

	ret = mtk_pmic_thermal_get_calib_data(dev, mt);
	if (ret)
		return ret;

	for (int i = 0; i < mt->data->num_sensors; i++) {
		ret = mtk_pmic_thermal_init_sensor(mt, i);
		if (ret)
			return ret;
	}

	return 0;
}

static const char *const mt6323_adc_channels[] = { "vts" };

static const struct mtk_thermal_data mt6323_thermal_data = {
	.sensors = mt6323_adc_channels,
	.num_sensors = ARRAY_SIZE(mt6323_adc_channels),
	.temp_min = MT6323_TEMP_MIN,
	.temp_max = MT6323_TEMP_MAX,
	.extract_efuse = mtk_pmic_thermal_extract_efuse_mt6323,
	.precalc = mtk_pmic_thermal_precalc_mt6323,
};

static const char *const mt6359_adc_channels[] = {
	"chip", "vcore", "vproc", "vgpu"
};

static const struct mtk_thermal_data mt6359_thermal_data = {
	.sensors = mt6359_adc_channels,
	.num_sensors = ARRAY_SIZE(mt6359_adc_channels),
	.temp_min = MT6359_TEMP_MIN,
	.temp_max = MT6359_TEMP_MAX,
	.read_calib = mtk_pmic_thermal_read_calib_mt6359,
};

static const struct of_device_id mtk_pmic_thermal_of_match[] = {
	{ .compatible = "mediatek,mt6323-thermal",
	  .data = &mt6323_thermal_data },
	{ .compatible = "mediatek,mt6359-thermal",
	  .data = &mt6359_thermal_data },
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, mtk_pmic_thermal_of_match);

static struct platform_driver mtk_pmic_thermal_driver = {
	.probe = mtk_pmic_thermal_probe,
	.driver = {
		.name = "mtk-pmic-thermal",
		.of_match_table = mtk_pmic_thermal_of_match,
	},
};
module_platform_driver(mtk_pmic_thermal_driver);

MODULE_DESCRIPTION("MediaTek PMIC thermal driver");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS("IIO_CONSUMER");
