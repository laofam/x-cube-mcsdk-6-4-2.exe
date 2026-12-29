/* minimal stub for the bare-metal experiment: hso.h includes <string.h> for memset.
   The prototype must match the compiler's builtin signature (size_t, not unsigned
   long), otherwise clang does not treat memset as a builtin and loses the alignment
   information of the destination (which selects __aeabi_memclr4 instead of
   __aeabi_memclr). */
#include <stddef.h>
void *memset(void *s, int c, size_t n);
