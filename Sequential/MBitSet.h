#pragma once
#include <assert.h>
#include <nmmintrin.h>
#include <algorithm>
#include <cstdint>

#ifdef __SSE2__
#include <immintrin.h>
#include <malloc.h>
#define AllocBuf(sz) _mm_malloc((sz), 16)
#define FreeBuf(ptr) _mm_free(ptr)
#else
#define AllocBuf(sz) malloc(sz)
#define FreeBuf(ptr) free(ptr);
#endif

class MBitSet32 {
public:
	int n;
	int cap;
	uint32_t *buf;

	MBitSet32() {
		buf = nullptr;
		cap = n = 0;
	}

	MBitSet32(int range) {
		n = range >> 5;
		cap = range;
		buf = (uint32_t*)AllocBuf((n + 1) * sizeof(uint32_t));
		memset(buf,0,sizeof(uint32_t)*(n+1));
	}

	MBitSet32(const MBitSet32& mbs) {
		n = mbs.n;
		cap = mbs.cap;
		buf = (uint32_t*)AllocBuf((n + 1) * sizeof(uint32_t));
		memcpy(buf,mbs.buf,sizeof(uint32_t)*(n+1));
	}

	MBitSet32& operator=(const MBitSet32& mbs) {
		n = mbs.n;
		cap = mbs.cap;
		if (buf != nullptr)
			FreeBuf(buf);
		buf = (uint32_t*)AllocBuf((n + 1) * sizeof(uint32_t));
		memcpy(buf,mbs.buf,sizeof(uint32_t)*(n+1));
		return (*this);
	}

	~MBitSet32() {
		if (buf != nullptr)
			FreeBuf(buf);
	}

	void clear() {
		memset(buf,0,sizeof(uint32_t)*(n+1));
	}

	void flip() {
		for (int i = 0; i <= n; ++i)
			buf[i] = ~buf[i];
	}

	void set(int x) {

		buf[x >> 5] ^= (unsigned)1 << (x & 31);
	}

	bool test(int x) {
		return buf[x >> 5] >> (x & 31) & 1;
	}

	bool empty() {
		for (int i = 0; i <= n; ++i)
			if (buf[i])
				return false;
		return true;
	}

	void operator &=(const MBitSet32 &rhs) {
		for (int i = 0; i <= n; ++i)
			this->buf[i] &= rhs.buf[i];
	}

	int size() {
		int sum = 0;
		for (int i = 0; i <= n; i++) {
			sum += _mm_popcnt_u32(buf[i]);
		}
		return sum;
	}

	int intersect(const MBitSet32 &mbs) {
		int sum = 0;
		for (int i = 0; i <= n; i++) {
			sum += _mm_popcnt_u32(buf[i] & mbs.buf[i]);
		}
		return sum;
	}

};
