/*
 * Python wrapper for Exim local_scan feature
 *
 * 2002-10-20  Barry Pederson <bp@barryp.org>
 *
 */
#include <errno.h>

#include "local_scan.h"

/* ---- Exim-Python Local Scan Shim --------

 * The shim dynamically loads Python modules and calls specified functions,
 * enabling flexible email processing without recompiling Exim.
 * Loading different python versions is based on /var/lib/local_scan_python3 flag
 */


int local_scan(int fd, uschar **return_text)
    {
    void *handle;
    int (*local_scan_func)(int, uschar **);
    char *error;
    int result = LOCAL_SCAN_ACCEPT;
    const char *so_path;

    if (!expy_enabled) {
        return LOCAL_SCAN_ACCEPT;
    }

    /* Determine the path to the shared library */
    if (access("/var/lib/local_scan_python3", F_OK) == 0) {
        so_path = "./expy_local_scan3.so";
    } else {
        so_path = "./expy_local_scan2.so";
    }

    /* Load the shared library */
    handle = dlopen(so_path, RTLD_LAZY);
    if (!handle) {
        *return_text = string_sprintf("dlopen failed: %s", dlerror());
        return LOCAL_SCAN_TEMPFAIL;
    }

    /* Clear any existing error */
    dlerror();

    /* Get the function pointer */
    local_scan_func = (int (*)(int, uschar **)) dlsym(handle, "local_scan");
    error = dlerror();
    if (error != NULL) {
        *return_text = string_sprintf("dlsym failed: %s", error);
        dlclose(handle);
        return LOCAL_SCAN_TEMPFAIL;
    }

    /* Call the function */
    result = (*local_scan_func)(fd, return_text);

    /* Clean up */
    dlclose(handle);

    return result;
    }

/*-------- EOF --------------*/
