/* SipHash-2-4 reference vector for a zero-length message and key 00..0f. */
#include <stdint.h>
#include <stdio.h>

#define __bounded(args)
#include <crypto/siphash.h>

int
main(void)
{
	SIPHASH_KEY key;
	uint8_t message[1] = { 0 };
	uint8_t *bytes = (uint8_t *)&key;
	unsigned int i;
	uint64_t result;

	for (i = 0; i < sizeof (key); i++)
		bytes[i] = i;
	result = SipHash24(&key, message, 0);
	if (result != UINT64_C(0x726fdb47dd0e0e31)) {
		fprintf(stderr, "unexpected SipHash-2-4 result: %016llx\n",
		    (unsigned long long)result);
		return (1);
	}
	return (0);
}
