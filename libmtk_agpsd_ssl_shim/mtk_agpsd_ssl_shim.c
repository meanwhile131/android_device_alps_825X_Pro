/*
 * (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <dlfcn.h>
#include <stddef.h>

typedef const void *(*ssl_method_fn_t)(void);

static const void *resolve_method(const char *name) {
    ssl_method_fn_t fn = (ssl_method_fn_t)dlsym(RTLD_DEFAULT, name);
    if (fn == NULL) {
        return NULL;
    }
    return fn();
}

const void *SSLv23_client_method(void) {
    return resolve_method("TLS_client_method");
}

const void *SSLv23_server_method(void) {
    return resolve_method("TLS_server_method");
}

const void *SSLv3_client_method(void) {
    return resolve_method("TLS_client_method");
}

const void *SSLv3_server_method(void) {
    return resolve_method("TLS_server_method");
}
