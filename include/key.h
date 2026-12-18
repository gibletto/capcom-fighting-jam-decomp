/* The lever and button bits of a fighter's switch words. Left and right are turned by its facing:
   KEY_FORWARD is toward the opponent, KEY_BACK away. */
#ifndef KEY_H
#define KEY_H

#define KEY_UP      0x0001
#define KEY_DOWN    0x0002
#define KEY_FORWARD 0x0004
#define KEY_BACK    0x0008
#define KEY_LK      0x0010
#define KEY_MK      0x0020
#define KEY_HK      0x0040
#define KEY_L2      0x0080 /* the console pad's L2 */
#define KEY_LP      0x0100
#define KEY_MP      0x0200
#define KEY_HP      0x0400
#define KEY_L1      0x0800 /* the console pad's L1 */
#define KEY_SELECT  0x4000 /* the console pad's select */
#define KEY_START   0x8000

/* the lever's own left and right, as the system switch words (sys_sw_buff) have them */
#define KEY_LEFT    0x0004
#define KEY_RIGHT   0x0008

#define KEY_LEVER   (KEY_UP | KEY_DOWN | KEY_FORWARD | KEY_BACK)
#define KEY_KICK    (KEY_LK | KEY_MK | KEY_HK)
#define KEY_PUNCH   (KEY_LP | KEY_MP | KEY_HP)
#define KEY_BUTTON  (KEY_LK | KEY_MK | KEY_HK | KEY_LP | KEY_MP | KEY_HP)
#define KEY_ANY_BUTTON (KEY_BUTTON | KEY_L1 | KEY_L2)

/* the buttons a fighter (PLW) holds, which pick its entrance's, win's or taunt's line */
#define SW_BUTTON(pw) ((short)((pw)->pl_sw_buff.new & KEY_BUTTON))

/* the menus' OK and cancel buttons, which the overseas discs moved */
#ifdef TARGET_OVERSEAS
#define KEY_OK     KEY_LK
#define KEY_CANCEL KEY_MP
#else
#define KEY_OK     KEY_MK
#define KEY_CANCEL KEY_LK
#endif

#endif
