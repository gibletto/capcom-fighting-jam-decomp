/* The PS2 library's controller vibration (libvib). */
#ifndef LIBVIB_H
#define LIBVIB_H

int sceVibGetProfile(int socket_number, unsigned char *profile);
int sceVibSetActParam(int socket_number, int profile_size, unsigned char *profile, int data_size,
                      unsigned char *data);

#endif
