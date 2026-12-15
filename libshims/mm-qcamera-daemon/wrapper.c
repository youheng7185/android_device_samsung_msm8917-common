#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	(void)argc;
	setenv("LD_PRELOAD", "/system/vendor/lib/libshim_qcamerad.so", 1);
	setenv("LD_LIBRARY_PATH", "/system/vendor/lib/camera-stock:/system/vendor/lib", 1);
	argv[0] = "/system/vendor/bin/mm-qcamera-daemon";
	execv(argv[0], argv);
	return 1;
}
