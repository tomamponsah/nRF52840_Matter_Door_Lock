/*
 * VBUS-gated USB for low power on battery.
 *
 * The nRF USB driver (udc_nrf.c) requests the 16 MHz HFXO as soon as USB is
 * enabled -- whether or not a cable is connected -- and only releases it when
 * USB is disabled. With the board's default CONFIG_CDC_ACM_SERIAL_ENABLE_AT_BOOT=y
 * that pinned the HFXO on forever and kept the device at ~1.4 mA on battery.
 *
 * With ENABLE_AT_BOOT=n (prj.conf), the stack still initializes the USB device
 * and the CDC-ACM console at boot (cdc_acm_serial.c, APPLICATION prio 90) but
 * leaves it disabled. This hook (APPLICATION prio 99, i.e. right after) then:
 *   - enables USB when VBUS appears (cable plugged in)  -> shell/logs work
 *   - disables USB when VBUS goes away (cable removed)  -> HFXO released
 * and checks VBUS once at boot, because a VBUS event raised before this
 * callback was registered is dropped by the stack.
 *
 * Logs printed while USB is disabled are discarded (cdc_acm_poll_out never
 * blocks without flow control), so nothing stalls on battery.
 */

#include <zephyr/init.h>
#include <zephyr/sys/iterable_sections.h>
#include <zephyr/usb/usbd.h>
#include <hal/nrf_power.h>

static void usb_vbus_msg_cb(struct usbd_context *const ctx, const struct usbd_msg *msg)
{
	switch (msg->type) {
	case USBD_MSG_VBUS_READY:
		/* -EALREADY if the boot-time check already enabled it: harmless. */
		(void)usbd_enable(ctx);
		break;
	case USBD_MSG_VBUS_REMOVED:
		(void)usbd_disable(ctx);
		break;
	default:
		break;
	}
}

static int usb_vbus_gate_init(void)
{
	STRUCT_SECTION_FOREACH(usbd_context, ctx) {
		if (!usbd_can_detect_vbus(ctx)) {
			/* Hardware has NO VBUS detector at all (never the case on the
			 * nRF52840, whose driver reports can_detect_vbus = true): we could
			 * never notice a plug-in, so keep USB always on as before.
			 * This is NOT the "no cable present" case -- that is handled below. */
			(void)usbd_enable(ctx);
			continue;
		}

		/* Register first, then sample VBUS, so no plug-in can slip between. */
		(void)usbd_msg_register_cb(ctx, usb_vbus_msg_cb);

		if (nrf_power_usbregstatus_vbusdet_get(NRF_POWER)) {
			(void)usbd_enable(ctx);
		}
	}

	return 0;
}

/* After cdc_acm_serial_init_device() (APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY=90). */
SYS_INIT(usb_vbus_gate_init, APPLICATION, 99);
