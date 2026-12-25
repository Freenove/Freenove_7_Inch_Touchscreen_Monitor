// SPDX-License-Identifier: GPL-2.0
/*
 * panel-freenove-ek79007.c - DRM panel driver for the Freenove "7inch C"
 * MIPI-DSI display (EK79007 glass, 1024x600).
 *
 * Power-up order in prepare():
 *   1. enable vdd (IOVCC)
 *   2. enable avdd (AVDD)
 *   3. assert reset for 60ms, then release it for 60ms
 *   4. vendor DCS register writes, then Sleep Out
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/media-bus-format.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_connector.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_of.h>
#include <drm/drm_panel.h>

struct freenove_panel {
	struct drm_panel base;
	struct mipi_dsi_device *dsi;
	struct regulator *vdd;
	struct regulator *avdd;
	struct gpio_desc *reset;
	enum drm_panel_orientation orientation;
};

static inline struct freenove_panel *to_freenove_panel(struct drm_panel *panel)
{
	return container_of(panel, struct freenove_panel, base);
}

static const struct drm_display_mode freenove_panel_mode = {
	.clock = 51700,

	.hdisplay = 1024,
	.hsync_start = 1024 + 160,
	.hsync_end = 1024 + 160 + 10,
	.htotal = 1024 + 160 + 10 + 160,

	.vdisplay = 600,
	.vsync_start = 600 + 12,
	.vsync_end = 600 + 12 + 1,
	.vtotal = 600 + 12 + 1 + 23,
};

static const u8 freenove_panel_seq[][2] = {
	{ 0x80, 0x8b },
	{ 0x81, 0x78 },
	{ 0x82, 0x84 },
	{ 0x83, 0x88 },
	{ 0x84, 0xa8 },
	{ 0x85, 0xe3 },
	{ 0x86, 0x88 },
	{ 0x87, 0x5a },
	{ 0xb0, 0x80 },
	{ 0xb1, 0x30 },
	{ 0xb2, 0x50 },
};

static int freenove_panel_init(struct freenove_panel *ctx)
{
	struct mipi_dsi_device *dsi = ctx->dsi;
	unsigned int i;
	u8 value;
	int ret;

	for (i = 0; i < ARRAY_SIZE(freenove_panel_seq); i++) {
		value = freenove_panel_seq[i][1];
		ret = mipi_dsi_dcs_write(dsi, freenove_panel_seq[i][0],
					 &value, sizeof(value));
		if (ret < 0) {
			dev_err(&dsi->dev,
				"failed to write init reg 0x%02x: %d\n",
				freenove_panel_seq[i][0], ret);
			return ret;
		}
	}

	ret = mipi_dsi_dcs_exit_sleep_mode(dsi);
	if (ret < 0) {
		dev_err(&dsi->dev, "sleep out (0x11) failed: %d\n", ret);
		return ret;
	}
	usleep_range(5000, 6000);

	return 0;
}

static int freenove_panel_prepare(struct drm_panel *panel)
{
	struct freenove_panel *ctx = to_freenove_panel(panel);
	int ret;

	ret = regulator_enable(ctx->vdd);
	if (ret)
		return ret;

	ret = regulator_enable(ctx->avdd);
	if (ret)
		goto err_disable_vdd;

	/* reset-gpios is active-low: logical 1 asserts, logical 0 releases */
	gpiod_set_value_cansleep(ctx->reset, 1);
	msleep(60);
	gpiod_set_value_cansleep(ctx->reset, 0);
	msleep(60);

	ret = freenove_panel_init(ctx);
	if (ret)
		goto err_disable_avdd;

	return 0;

err_disable_avdd:
	gpiod_set_value_cansleep(ctx->reset, 1);
	regulator_disable(ctx->avdd);
err_disable_vdd:
	regulator_disable(ctx->vdd);
	return ret;
}

static int freenove_panel_unprepare(struct drm_panel *panel)
{
	struct freenove_panel *ctx = to_freenove_panel(panel);

	mipi_dsi_dcs_enter_sleep_mode(ctx->dsi);
	msleep(120);

	gpiod_set_value_cansleep(ctx->reset, 1);
	msleep(20);

	regulator_disable(ctx->avdd);
	msleep(20);

	regulator_disable(ctx->vdd);

	return 0;
}

static int freenove_panel_get_modes(struct drm_panel *panel,
				    struct drm_connector *connector)
{
	static const u32 bus_fmts[] = { MEDIA_BUS_FMT_RGB888_1X24 };
	struct drm_display_info *info = &connector->display_info;
	struct freenove_panel *ctx = to_freenove_panel(panel);
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(connector->dev, &freenove_panel_mode);
	if (!mode)
		return 0;

	mode->type |= DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	drm_mode_set_name(mode);
	drm_mode_probed_add(connector, mode);

	info->width_mm = 154;
	info->height_mm = 86;
	drm_display_info_set_bus_formats(info, bus_fmts,
					 ARRAY_SIZE(bus_fmts));
	connector->display_info.bpc = 8;

	if (ctx->orientation != DRM_MODE_PANEL_ORIENTATION_UNKNOWN)
		drm_connector_set_panel_orientation(connector,
						    ctx->orientation);

	return 1;
}

static enum drm_panel_orientation
freenove_panel_get_orientation(struct drm_panel *panel)
{
	struct freenove_panel *ctx = to_freenove_panel(panel);

	return ctx->orientation;
}

static const struct drm_panel_funcs freenove_panel_funcs = {
	.prepare = freenove_panel_prepare,
	.unprepare = freenove_panel_unprepare,
	.get_modes = freenove_panel_get_modes,
	.get_orientation = freenove_panel_get_orientation,
};

static int freenove_panel_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct freenove_panel *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	mipi_dsi_set_drvdata(dsi, ctx);
	ctx->dsi = dsi;

	ctx->orientation = DRM_MODE_PANEL_ORIENTATION_UNKNOWN;
	of_drm_get_panel_orientation(dev->of_node, &ctx->orientation);

	ctx->vdd = devm_regulator_get(dev, "vdd");
	if (IS_ERR(ctx->vdd))
		return dev_err_probe(dev, PTR_ERR(ctx->vdd),
				     "failed to get vdd regulator\n");

	ctx->avdd = devm_regulator_get(dev, "avdd");
	if (IS_ERR(ctx->avdd))
		return dev_err_probe(dev, PTR_ERR(ctx->avdd),
				     "failed to get avdd regulator\n");

	ctx->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset))
		return dev_err_probe(dev, PTR_ERR(ctx->reset),
				     "failed to get reset GPIO\n");

	drm_panel_init(&ctx->base, dev, &freenove_panel_funcs,
		       DRM_MODE_CONNECTOR_DSI);
	ctx->base.prepare_prev_first = true;

	ret = drm_panel_of_backlight(&ctx->base);
	if (ret)
		return dev_err_probe(dev, ret, "failed to get backlight\n");

	drm_panel_add(&ctx->base);

	dsi->mode_flags = MIPI_DSI_MODE_VIDEO_HSE | MIPI_DSI_MODE_VIDEO |
			  MIPI_DSI_MODE_LPM | MIPI_DSI_CLOCK_NON_CONTINUOUS;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->lanes = 2;

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->base);
		return dev_err_probe(dev, ret, "failed to attach to DSI host\n");
	}

	return 0;
}

static void freenove_panel_shutdown(struct mipi_dsi_device *dsi)
{
	struct freenove_panel *ctx = mipi_dsi_get_drvdata(dsi);

	gpiod_set_value_cansleep(ctx->reset, 1);
	regulator_disable(ctx->avdd);
	regulator_disable(ctx->vdd);
}

static void freenove_panel_remove(struct mipi_dsi_device *dsi)
{
	struct freenove_panel *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->base);
}

static const struct of_device_id freenove_panel_of_match[] = {
	{ .compatible = "freenove,ek79007-7inch-c" },
	{ }
};
MODULE_DEVICE_TABLE(of, freenove_panel_of_match);

static struct mipi_dsi_driver freenove_panel_dsi_driver = {
	.probe = freenove_panel_probe,
	.remove = freenove_panel_remove,
	.shutdown = freenove_panel_shutdown,
	.driver = {
		.name = "panel-freenove-ek79007",
		.of_match_table = freenove_panel_of_match,
	},
};
module_mipi_dsi_driver(freenove_panel_dsi_driver);

MODULE_DESCRIPTION("DRM panel driver for the Freenove 7\" EK79007 DSI panel");
MODULE_AUTHOR("Zhentao-Lin");
MODULE_LICENSE("GPL");
