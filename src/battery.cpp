/*
 * Battery voltage / percentage for the Seeed XIAO nRF52840.
 */

#include "battery.h"

#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(app, CONFIG_CHIP_APP_LOG_LEVEL);

namespace
{
/* Battery sense channel + divider-enable pin, from boards/xiao_ble_nrf52840.overlay. */
const struct adc_dt_spec sBattAdc = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));
const struct gpio_dt_spec sVbatEnable = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), vbat_read_enable_gpios);

/* XIAO nRF52840 onboard divider: VBAT = Vpin * (1000k + 510k) / 510k.
 * CALIBRATE: if the logged voltage disagrees with a multimeter, tweak these. */
constexpr int kDividerNum = 1510;
constexpr int kDividerDen = 510;

/* Single-cell LiPo empty/full thresholds (mV) for the % curve. */
constexpr int kBatEmptyMv = 3300;
constexpr int kBatFullMv = 4200;
} /* namespace */

namespace Battery
{

bool Init()
{
	if (!adc_is_ready_dt(&sBattAdc) || !gpio_is_ready_dt(&sVbatEnable)) {
		LOG_ERR("Battery ADC/GPIO not ready");
		return false;
	}
	if (adc_channel_setup_dt(&sBattAdc) < 0) {
		LOG_ERR("Battery ADC channel setup failed");
		return false;
	}
	/* Keep the divider disconnected until we sample, to save power. */
	gpio_pin_configure_dt(&sVbatEnable, GPIO_OUTPUT_INACTIVE);
	return true;
}

int ReadMilliVolts()
{
	int16_t sample = 0;
	struct adc_sequence seq = {
		.buffer = &sample,
		.buffer_size = sizeof(sample),
	};
	if (adc_sequence_init_dt(&sBattAdc, &seq) < 0) {
		return -1;
	}

	gpio_pin_set_dt(&sVbatEnable, 1); /* enable divider (active low) */
	k_msleep(10);                     /* let it settle */
	int err = adc_read_dt(&sBattAdc, &seq);
	gpio_pin_set_dt(&sVbatEnable, 0); /* disconnect divider to save power */
	if (err < 0) {
		return -1;
	}

	int32_t mv = sample;
	if (adc_raw_to_millivolts_dt(&sBattAdc, &mv) < 0) {
		return -1;
	}
	return mv * kDividerNum / kDividerDen; /* pin mV -> battery mV */
}

int PercentFromMilliVolts(int milliVolts)
{
	if (milliVolts < 0) {
		return -1;
	}
	int pct = (milliVolts - kBatEmptyMv) * 100 / (kBatFullMv - kBatEmptyMv);
	return CLAMP(pct, 0, 100);
}

int Percent()
{
	return PercentFromMilliVolts(ReadMilliVolts());
}

} /* namespace Battery */
