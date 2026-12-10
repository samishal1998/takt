// Interpose the read-only pressure query in the test process only.
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>

static int test_sysctlbyname(const char *name, void *old_value,
                            size_t *old_size, void *new_value, size_t new_size)
{
    if (strcmp(name, "kern.memorystatus_vm_pressure_level") == 0 &&
        old_value != NULL && old_size != NULL && *old_size >= sizeof(int) &&
        new_value == NULL && new_size == 0) {
        const char *initial = getenv("TAKT_TEST_INITIAL_PRESSURE");
        static unsigned samples;
        // Keep critical pressure through budget discovery and startup sampling,
        // then lower it to warning so runtime must resample before it can admit.
        int pressure = initial != NULL && strcmp(initial, "critical") == 0 &&
                       samples++ < 3 ? 4 : 2;
        memcpy(old_value, &pressure, sizeof(pressure));
        *old_size = sizeof(pressure);
        return 0;
    }
    return sysctlbyname(name, old_value, old_size, new_value, new_size);
}

__attribute__((used, section("__DATA,__interpose")))
static const struct {
    __typeof__(&sysctlbyname) replacement;
    __typeof__(&sysctlbyname) original;
} memory_pressure_interposition = {test_sysctlbyname, sysctlbyname};
