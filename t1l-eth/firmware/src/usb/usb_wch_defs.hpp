// usb_wch_defs.hpp - USB constants ch32fun does not define for the CH32X035.
//
// Values copied from WCH's ch32x035_usb.h and CDC example (framework-wch-noneos-sdk,
// Peripheral/ch32x035/inc, (c) Nanjing Qinheng Microelectronics), checked one by one when
// the firmware moved from PlatformIO + WCH SDK to ch32fun.
#pragma once

#include <stdint.h>

#ifndef CDC_GET_LINE_CODING
#define CDC_GET_LINE_CODING         0X21
#endif
#ifndef CDC_SEND_BREAK
#define CDC_SEND_BREAK              0X23
#endif
#ifndef CDC_SET_LINE_CODING
#define CDC_SET_LINE_CODING         0x20
#endif
#ifndef CDC_SET_LINE_CTLSTE
#define CDC_SET_LINE_CTLSTE         0X22
#endif
#ifndef USBFS_UD_PD_DIS
#define USBFS_UD_PD_DIS             0x80
#endif
#ifndef USBFS_UD_PORT_EN
#define USBFS_UD_PORT_EN            0x01
#endif
#ifndef USBFS_UEP1_TX_EN
#define USBFS_UEP1_TX_EN            0x40
#endif
#ifndef USBFS_UEP2_RX_EN
#define USBFS_UEP2_RX_EN            0x08
#endif
#ifndef USBFS_UEP3_TX_EN
#define USBFS_UEP3_TX_EN            0x40
#endif
#ifndef USBFS_UIF_BUS_RST
#define USBFS_UIF_BUS_RST           0x01
#endif
#ifndef USBFS_UIF_SUSPEND
#define USBFS_UIF_SUSPEND           0x04
#endif
#ifndef USBFS_UIF_TRANSFER
#define USBFS_UIF_TRANSFER          0x02
#endif
#ifndef USBFS_UIS_ENDP_MASK
#define USBFS_UIS_ENDP_MASK         0x0F
#endif
#ifndef USBFS_UIS_TOG_OK
#define USBFS_UIS_TOG_OK            0x40
#endif
#ifndef USBFS_UIS_TOKEN_IN
#define USBFS_UIS_TOKEN_IN          0x20
#endif
#ifndef USBFS_UIS_TOKEN_MASK
#define USBFS_UIS_TOKEN_MASK        0x30
#endif
#ifndef USBFS_UIS_TOKEN_OUT
#define USBFS_UIS_TOKEN_OUT         0x00
#endif
#ifndef USBFS_UIS_TOKEN_SETUP
#define USBFS_UIS_TOKEN_SETUP       0x30
#endif
#ifndef USBFS_UIS_TOKEN_SOF
#define USBFS_UIS_TOKEN_SOF         0x10
#endif
#ifndef USB_CLEAR_FEATURE
#define USB_CLEAR_FEATURE           0x01
#endif
#ifndef USB_DESCR_TYP_CONFIG
#define USB_DESCR_TYP_CONFIG        0x02
#endif
#ifndef USB_DESCR_TYP_DEVICE
#define USB_DESCR_TYP_DEVICE        0x01
#endif
#ifndef USB_DESCR_TYP_STRING
#define USB_DESCR_TYP_STRING        0x03
#endif
#ifndef USB_GET_CONFIGURATION
#define USB_GET_CONFIGURATION       0x08
#endif
#ifndef USB_GET_DESCRIPTOR
#define USB_GET_DESCRIPTOR          0x06
#endif
#ifndef USB_GET_INTERFACE
#define USB_GET_INTERFACE           0x0A
#endif
#ifndef USB_GET_STATUS
#define USB_GET_STATUS              0x00
#endif
#ifndef USB_REQ_FEAT_ENDP_HALT
#define USB_REQ_FEAT_ENDP_HALT      0x00
#endif
#ifndef USB_REQ_FEAT_REMOTE_WAKEUP
#define USB_REQ_FEAT_REMOTE_WAKEUP  0x01
#endif
#ifndef USB_REQ_RECIP_DEVICE
#define USB_REQ_RECIP_DEVICE        0x00
#endif
#ifndef USB_REQ_RECIP_ENDP
#define USB_REQ_RECIP_ENDP          0x02
#endif
#ifndef USB_REQ_RECIP_MASK
#define USB_REQ_RECIP_MASK          0x1F
#endif
#ifndef USB_REQ_TYP_CLASS
#define USB_REQ_TYP_CLASS           0x20
#endif
#ifndef USB_REQ_TYP_MASK
#define USB_REQ_TYP_MASK            0x60
#endif
#ifndef USB_REQ_TYP_STANDARD
#define USB_REQ_TYP_STANDARD        0x00
#endif
#ifndef USB_SET_ADDRESS
#define USB_SET_ADDRESS             0x05
#endif
#ifndef USB_SET_CONFIGURATION
#define USB_SET_CONFIGURATION       0x09
#endif
#ifndef USB_SET_FEATURE
#define USB_SET_FEATURE             0x03
#endif
#ifndef USB_SET_INTERFACE
#define USB_SET_INTERFACE           0x0B
#endif

typedef struct __attribute__((packed)) _USB_SETUP_REQ
{
    uint8_t  bRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} USB_SETUP_REQ, *PUSB_SETUP_REQ;
