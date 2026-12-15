#define LOG_TAG "cam_abi_shim"

#include <log/log.h>
#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_SENSOR_NAME 32
#define OLD_SUB_MODULE_MAX 12
#define NEW_SUB_MODULE_MAX 14

#define CAM_IOCTL_OLD 0xC0BC56CAu
#define CAM_IOCTL_NEW 0xC0CC56CAu
#define CAM_SENSOR_CFG_OLD 0xC09856C1u
#define CAM_SENSOR_CFG_NEW 0xC0A856C1u
#define CFG_GET_SENSOR_INFO 8

#define ISP_CFG_STREAM_OLD 0xC02C56C5u
#define ISP_CFG_STREAM_NEW 0xC03056C5u
#define VFE_AXI_SRC_MAX 8

struct isp_cfg_stream_old {
	uint8_t num_streams;
	uint32_t stream_handle[VFE_AXI_SRC_MAX];
	uint32_t cmd;
	uint32_t hw_state;
};

struct isp_cfg_stream_new {
	uint8_t num_streams;
	uint32_t stream_handle[VFE_AXI_SRC_MAX];
	uint32_t cmd;
	uint8_t sync_frame_id_src;
	uint32_t hw_state;
};

_Static_assert(sizeof(struct isp_cfg_stream_old) == 0x2c, "old isp cfg size");
_Static_assert(sizeof(struct isp_cfg_stream_new) == 0x30, "new isp cfg size");

struct sensor_info_old {
	char sensor_name[MAX_SENSOR_NAME];
	uint32_t session_id;
	int32_t subdev_id[OLD_SUB_MODULE_MAX];
	int32_t subdev_intf[OLD_SUB_MODULE_MAX];
	uint8_t is_mount_angle_valid;
	uint32_t sensor_mount_angle;
	int32_t modes_supported;
	int32_t position;
};

struct sensor_info_new {
	char sensor_name[MAX_SENSOR_NAME];
	uint32_t session_id;
	int32_t subdev_id[NEW_SUB_MODULE_MAX];
	int32_t subdev_intf[NEW_SUB_MODULE_MAX];
	uint8_t is_mount_angle_valid;
	uint32_t sensor_mount_angle;
	int32_t modes_supported;
	int32_t position;
};

struct sensor_init_old {
	uint32_t cfgtype;
	struct sensor_info_old probed_info;
	char entity_name[MAX_SENSOR_NAME];
	union {
		void *setting;
	} cfg;
};

struct sensor_init_new {
	uint32_t cfgtype;
	struct sensor_info_new probed_info;
	char entity_name[MAX_SENSOR_NAME];
	union {
		void *setting;
	} cfg;
};

_Static_assert(sizeof(struct sensor_init_old) == 0xbc, "old cfg size");
_Static_assert(sizeof(struct sensor_init_new) == 0xcc, "new cfg size");

struct sensorb_cfg_old {
	int cfgtype;
	union {
		struct sensor_info_old sensor_info;
		uint32_t sensor_init_params[3];
		void *setting;
	} cfg;
};

struct sensorb_cfg_new {
	int cfgtype;
	union {
		struct sensor_info_new sensor_info;
		uint32_t sensor_init_params[3];
		void *setting;
	} cfg;
};

_Static_assert(sizeof(struct sensorb_cfg_old) == 0x98, "old sensorb cfg size");
_Static_assert(sizeof(struct sensorb_cfg_new) == 0xa8, "new sensorb cfg size");

static void old_to_new(const struct sensor_init_old *old,
		struct sensor_init_new *new_cfg)
{
	memset(new_cfg, 0, sizeof(*new_cfg));
	new_cfg->cfgtype = old->cfgtype;
	new_cfg->cfg.setting = old->cfg.setting;

	memcpy(new_cfg->probed_info.sensor_name,
		old->probed_info.sensor_name, MAX_SENSOR_NAME);
	new_cfg->probed_info.session_id = old->probed_info.session_id;
	memcpy(new_cfg->probed_info.subdev_id, old->probed_info.subdev_id,
		sizeof(old->probed_info.subdev_id));
	memcpy(new_cfg->probed_info.subdev_intf, old->probed_info.subdev_intf,
		sizeof(old->probed_info.subdev_intf));
	new_cfg->probed_info.is_mount_angle_valid =
		old->probed_info.is_mount_angle_valid;
	new_cfg->probed_info.sensor_mount_angle =
		old->probed_info.sensor_mount_angle;
	new_cfg->probed_info.modes_supported =
		old->probed_info.modes_supported;
	new_cfg->probed_info.position = old->probed_info.position;

	memcpy(new_cfg->entity_name, old->entity_name, MAX_SENSOR_NAME);
}

static void new_to_old(const struct sensor_init_new *new_cfg,
		struct sensor_init_old *old)
{
	memcpy(old->probed_info.sensor_name,
		new_cfg->probed_info.sensor_name, MAX_SENSOR_NAME);
	old->probed_info.session_id = new_cfg->probed_info.session_id;
	memcpy(old->probed_info.subdev_id, new_cfg->probed_info.subdev_id,
		sizeof(old->probed_info.subdev_id));
	memcpy(old->probed_info.subdev_intf, new_cfg->probed_info.subdev_intf,
		sizeof(old->probed_info.subdev_intf));
	old->probed_info.is_mount_angle_valid =
		new_cfg->probed_info.is_mount_angle_valid;
	old->probed_info.sensor_mount_angle =
		new_cfg->probed_info.sensor_mount_angle;
	old->probed_info.modes_supported =
		new_cfg->probed_info.modes_supported;
	old->probed_info.position = new_cfg->probed_info.position;

	memcpy(old->entity_name, new_cfg->entity_name, MAX_SENSOR_NAME);
}

static int translate_sensor_init_ioctl(int fd, void *arg)
{
	struct sensor_init_old *old = arg;
	struct sensor_init_new new_cfg;
	void *setting_copy = NULL;
	long rc;
	static int logged;

	if (!old)
		return -1;

	if (!logged) {
		ALOGI("translating legacy sensor init ioctl arg=%p", arg);
		logged = 1;
	}

	old_to_new(old, &new_cfg);

	if (old->cfgtype == 0 && old->cfg.setting) {
		uint8_t *s = old->cfg.setting;
		uint8_t *copy = malloc(1568);

		if (copy) {
			memcpy(copy, s, 1564);
			ALOGI("sensor %s: bypass_video_node_creation was %u, forcing 0",
				s, copy[1564]);
			copy[1564] = 0;
			new_cfg.cfg.setting = copy;
			setting_copy = copy;
		} else {
			ALOGE("sensor %s: no memory for slave-info copy", s);
		}
	}

	rc = syscall(SYS_ioctl, fd, (unsigned long)CAM_IOCTL_NEW, &new_cfg);
	if (rc >= 0)
		new_to_old(&new_cfg, old);

	free(setting_copy);
	return (int)rc;
}

static int translate_isp_cfg_stream_ioctl(int fd, void *arg)
{
	struct isp_cfg_stream_old *old = arg;
	struct isp_cfg_stream_new new_cfg;
	long rc;
	static int logged;

	if (!old)
		return -1;

	if (!logged) {
		ALOGI("translating legacy ISP CFG_STREAM ioctl arg=%p", arg);
		logged = 1;
	}

	memset(&new_cfg, 0, sizeof(new_cfg));
	new_cfg.num_streams = old->num_streams;
	memcpy(new_cfg.stream_handle, old->stream_handle,
		sizeof(new_cfg.stream_handle));
	new_cfg.cmd = old->cmd;
	new_cfg.hw_state = old->hw_state;

	rc = syscall(SYS_ioctl, fd, (unsigned long)ISP_CFG_STREAM_NEW,
		&new_cfg);
	if (rc >= 0) {
		old->num_streams = new_cfg.num_streams;
		memcpy(old->stream_handle, new_cfg.stream_handle,
			sizeof(old->stream_handle));
		old->cmd = new_cfg.cmd;
		old->hw_state = new_cfg.hw_state;
	}

	return (int)rc;
}

static int translate_sensor_cfg_ioctl(int fd, void *arg)
{
	struct sensorb_cfg_old *old = arg;
	struct sensorb_cfg_new new_cfg;
	long rc;

	if (!old)
		return -1;

	memset(&new_cfg, 0, sizeof(new_cfg));
	new_cfg.cfgtype = old->cfgtype;

	if (old->cfgtype == CFG_GET_SENSOR_INFO) {
		rc = syscall(SYS_ioctl, fd, (unsigned long)CAM_SENSOR_CFG_NEW,
			&new_cfg);
		if (rc >= 0) {
			memset(&old->cfg, 0, sizeof(old->cfg));
			memcpy(old->cfg.sensor_info.sensor_name,
				new_cfg.cfg.sensor_info.sensor_name,
				MAX_SENSOR_NAME);
			old->cfg.sensor_info.session_id =
				new_cfg.cfg.sensor_info.session_id;
			memcpy(old->cfg.sensor_info.subdev_id,
				new_cfg.cfg.sensor_info.subdev_id,
				sizeof(old->cfg.sensor_info.subdev_id));
			memcpy(old->cfg.sensor_info.subdev_intf,
				new_cfg.cfg.sensor_info.subdev_intf,
				sizeof(old->cfg.sensor_info.subdev_intf));
			old->cfg.sensor_info.is_mount_angle_valid =
				new_cfg.cfg.sensor_info.is_mount_angle_valid;
			old->cfg.sensor_info.sensor_mount_angle =
				new_cfg.cfg.sensor_info.sensor_mount_angle;
			old->cfg.sensor_info.modes_supported =
				new_cfg.cfg.sensor_info.modes_supported;
			old->cfg.sensor_info.position =
				new_cfg.cfg.sensor_info.position;
		}
		return (int)rc;
	}

	memcpy(&new_cfg.cfg, &old->cfg, sizeof(old->cfg));
	rc = syscall(SYS_ioctl, fd, (unsigned long)CAM_SENSOR_CFG_NEW,
		&new_cfg);
	if (rc >= 0)
		memcpy(&old->cfg, &new_cfg.cfg, sizeof(old->cfg));

	return (int)rc;
}

static int translate_enabled(void)
{
	static int enabled = -1;
	char value[PROP_VALUE_MAX];

	if (enabled < 0) {
		__system_property_get("persist.vendor.camera.shim", value);
		enabled = (value[0] != '0');
	}

	return enabled;
}

int ioctl(int fd, int request, ...)
{
	void *arg = NULL;
	va_list ap;

	va_start(ap, request);
	arg = va_arg(ap, void *);
	va_end(ap);

	if (!translate_enabled())
		return (int)syscall(SYS_ioctl, fd, (unsigned long)(uint32_t)request, arg);

	if ((uint32_t)request == CAM_IOCTL_OLD)
		return translate_sensor_init_ioctl(fd, arg);
	if ((uint32_t)request == CAM_SENSOR_CFG_OLD)
		return translate_sensor_cfg_ioctl(fd, arg);
	if ((uint32_t)request == ISP_CFG_STREAM_OLD)
		return translate_isp_cfg_stream_ioctl(fd, arg);

	return (int)syscall(SYS_ioctl, fd, (unsigned long)(uint32_t)request, arg);
}

void dump_list_of_daemon_fd(void) { ALOGE("rm -rf YOURQCOMDEVICE"); }

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
	(void)mutex;
	return 0;
}

void _ZN7android9CallStackC1EPKci(void) {}
void _ZN7android9CallStackC2EPKci(void) {}
void _ZN7android9CallStackD1Ev(void) {}
void _ZN7android9CallStackD2Ev(void) {}
void _ZN7android10InputQueue11finishEventEPNS_10InputEventEb(void) {}
void _ZN7android10InputQueue12attachLooperEPNS_6LooperEiPFiiiPvES3_(void) {}
void _ZN7android10InputQueue12detachLooperEv(void) {}
void _ZN7android10InputQueue16preDispatchEventEPNS_10InputEventE(void) {}
void _ZN7android10InputQueue8getEventEPPNS_10InputEventE(void) {}
void _ZN7android10InputQueue9hasEventsEv(void) {}
void _ZN7android29android_NativeActivity_finishEP15ANativeActivity(void) {}
void _ZN7android36android_NativeActivity_hideSoftInputEP15ANativeActivityi(void) {}
void _ZN7android36android_NativeActivity_showSoftInputEP15ANativeActivityi(void) {}
void _ZN7android36android_view_Surface_getNativeWindowEP7_JNIEnvP8_jobject(void) {}
void _ZN7android37android_NativeActivity_setWindowFlagsEP15ANativeActivityii(void) {}
void _ZN7android38android_NativeActivity_setWindowFormatEP15ANativeActivityi(void) {}
int _ZN7android15PermissionCache15checkPermissionERKNS_8String16Eij(void) { return 0; }
char *_Z35eglQueryStringImplementationANDROIDPvi(void) { return 0; }
void _ZN7android13AppOpsManagerC1Ev(void) {}
int _ZN7android13AppOpsManager18permissionToOpCodeERKNS_8String16E(void) { return -1; }
void *_ZN7android21IPermissionController11asInterfaceERKNS_2spINS_7IBinderEEE(void) { return 0; }
#include <netdb.h>
int android_getaddrinfofornet(const char *hostname, const char *service,
		const struct addrinfo *hints, unsigned netid, unsigned mark,
		struct addrinfo **res) {
	return getaddrinfo(hostname, service, hints, res);
}
typedef uint16_t cam_char16;
cam_char16 *utf8_to_utf16_no_null_terminator(const uint8_t *src, size_t srcLen,
		cam_char16 *dst, size_t dstLen);
cam_char16 *utf8_to_utf16_n(const uint8_t *src, size_t srcLen,
		cam_char16 *dst, size_t dstLen) {
	return utf8_to_utf16_no_null_terminator(src, srcLen, dst, dstLen);
}
