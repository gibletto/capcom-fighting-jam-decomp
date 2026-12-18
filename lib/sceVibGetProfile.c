/* SCE's libvib: a pad's vibration motors, read and driven through libdbc's sockets. */
#include "libvib.h"
#include "string.h"

typedef struct {
    unsigned long func : 14;
    unsigned long dir : 2;
    unsigned long type : 8;
    unsigned long unit : 8;
} VIB_CMD;

int sceVibGetProfile(int socket_number, unsigned char *profile)
{
    int sceDbcReceiveData(); /* unprototyped: the command goes as all 64 bits */
    VIB_CMD cmd;
    int size;
    int ret;

    cmd.func = 2;
    cmd.dir = 2;
    cmd.type = 3;
    cmd.unit = 1;
    ret = sceDbcReceiveData(socket_number, cmd, &size, profile);
    if (ret < 0) {
        return ret;
    }
    return size;
}

int sceVibSetActParam(int socket_number, int profile_size, unsigned char *profile, int data_size,
                      unsigned char *data)
{
    int sceDbcSendData2();
    VIB_CMD cmd;
    struct {
        int profile_size;
        int data_size;
        unsigned char buff[40];
    } param;
    int size;

    size = sizeof(param.buff);
    cmd.func = 11;
    cmd.dir = 1;
    cmd.type = 3;
    cmd.unit = 1;
    param.data_size = data_size;
    memcpy(param.buff, data, data_size);
    param.profile_size = profile_size;
    memcpy(param.buff + data_size, profile, profile_size);
    return sceDbcSendData2(socket_number, cmd, &size, &param);
}
