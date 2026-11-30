#define LUA_LIB

#include <random> // uniform_int_distribution
#include <sstream>

#include "lua.h"
#include "lualib.h"
#include "lprefix.h"
#include "luaconf.h"
#include "lauxlib.h"
#include "lstring.h"
#include "lcryptolib.hpp"

#include "vendor/Soup/soup/adler32.hpp"
#include "vendor/Soup/soup/aes.hpp"
#include "vendor/Soup/soup/crc32.hpp"
#include "vendor/Soup/soup/crc32c.hpp"
#include "vendor/Soup/soup/Curve25519.hpp"
#include "vendor/Soup/soup/deflate.hpp"
#include "vendor/Soup/soup/HardwareRng.hpp"
#include "vendor/Soup/soup/lookup3.hpp"
#include "vendor/Soup/soup/lzf.hpp"
#include "vendor/Soup/soup/md5.hpp"
#include "vendor/Soup/soup/ripemd160.hpp"
#include "vendor/Soup/soup/rsa.hpp"
#include "vendor/Soup/soup/sha1.hpp"
#include "vendor/Soup/soup/sha256.hpp"
#include "vendor/Soup/soup/sha384.hpp"
#include "vendor/Soup/soup/sha512.hpp"
#include "vendor/Soup/soup/string.hpp"
#include "vendor/Soup/soup/whirlpool.hpp"


static int fnv1(lua_State *L)
{
  const auto FNV_offset_basis = 0xcbf29ce484222325ull;
  const auto FNV_prime = 0x100000001b3ull;
  uint64_t hash     = FNV_offset_basis;
  
  size_t l;
  const char* s = luaL_checklstring(L, 1, &l);
  for (; l--; ++s) {
    hash *= FNV_prime;
    hash ^= (uint8_t)*s;
  }

  lua_pushinteger(L, hash);
  return 1;
}


static int fnv1a32 (lua_State *L) {
  size_t size;
  const char *data = luaL_checklstring(L, 1, &size);
  uint32_t hash = 2166136261u;
  for (; size--; ++data) {
    hash ^= *reinterpret_cast<const uint8_t*>(data);
    hash *= 16777619u;
  }
  lua_pushinteger(L, hash);
  return 1;
}


static int fnv1a(lua_State *L)
{
  const auto FNV_offset_basis = 0xcbf29ce484222325ull;
  const auto FNV_prime = 0x100000001b3ull;
  uint64_t hash     = FNV_offset_basis;
  
  size_t l;
  const char *s = luaL_checklstring(L, 1, &l);
  for (; l--; ++s) {
    hash ^= (uint8_t)*s;
    hash *= FNV_prime;
  }

  lua_pushinteger(L, hash);
  return 1;
}


static int joaat(lua_State *L)
{
  /* get input */
  size_t size;
  const char* data = luaL_checklstring(L, 1, &size);

  /* do partial on input */
  size_t v3 = 0;
  uint32_t result = 0; /* initial = 0 */
  int v5 = 0;
  for (; v3 < size; result = ((uint32_t)(1025 * (v5 + result)) >> 6) ^ (1025 * (v5 + result))) {
    v5 = data[v3++];
  }

  /* finalise */
  result = (0x8001 * (((uint32_t)(9 * result) >> 11) ^ (9 * result)));

  /* done, give result */
  lua_pushinteger(L, result);
  return 1;
}


// Times33, a.k.a DJBX33A is the hashing algorithm used in PHP's hash table.
static int times33(lua_State *L)
{
  unsigned long hash = 0;
 
  size_t l;
  const char *s = luaL_checklstring(L, 1, &l);
  for (; l--; ++s) {
    hash = (hash * 33) ^ (unsigned long)*s;
  }
  
  lua_pushinteger(L, hash);
  return 1;
}


static int murmur1(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = (unsigned int)luaL_optinteger(L, 2, 0);
  const auto hash = MurmurHash1Aligned(text, (int)textLen, seed);
  lua_pushinteger(L, hash);
  return 1;
}

// P1: String
// P2: Seed
// P3: Boolean whether to follow alignment.
static int murmur2(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = luaL_optinteger(L, 2, 0);
  uint32_t hash;

  if (lua_toboolean(L, 3))
    hash = MurmurHashAligned2(text, (int)textLen, (uint32_t)seed);
  else
    hash = MurmurHash2(text, (int)textLen, (uint32_t)seed);

  lua_pushinteger(L, hash);
  return 1;
}


// x86_64
static int murmur64a(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = (uint64_t)luaL_optinteger(L, 2, 0);
  const auto hash = MurmurHash64A(text, (int)textLen, seed);
  lua_pushinteger(L, hash);
  return 1;
}


// 64-bit hash for 32-bit platforms
static int murmur64b(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = (uint64_t)luaL_optinteger(L, 2, 0);
  const auto hash = MurmurHash64B(text, (int)textLen, seed);
  lua_pushinteger(L, hash);
  return 1;
}


static int murmur2a(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = (uint32_t)luaL_optinteger(L, 2, 0);
  const auto hash = MurmurHash2A(text, (int)textLen, seed);
  lua_pushinteger(L, hash);
  return 1;
}


// Architecture independent.
static int murmur2neutral(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto seed = (uint32_t)luaL_optinteger(L, 2, 0);
  const auto hash = MurmurHashNeutral2(text, (int)textLen, seed);
  lua_pushinteger(L, hash);
  return 1;
}


// Just the name. I still prefer DJB.
static int superfasthash(lua_State *L)
{
  size_t textLen;
  const auto text = luaL_checklstring(L, 1, &textLen);
  const auto hash = SuperFastHash((const signed char*)text, (int)textLen);
  lua_pushinteger(L, hash);
  return 1;
}


static int djb2(lua_State *L)
{
  int c;
  auto str = luaL_checkstring(L, 1);
  unsigned long hash = 5381;

  while ((c = *str++))
    hash = ((hash << 5) + hash) + c; /* hash * 33 + c */

  lua_pushinteger(L, hash);
  return 1;
}


static int sdbm(lua_State *L)
{
  int c;
  auto str = luaL_checkstring(L, 1);
  unsigned long hash = 0;

  while ((c = *str++))
    hash = c + (hash << 6) + (hash << 16) - hash;

  lua_pushinteger(L, hash);
  return 1;
}


static int lookup3(lua_State *L)
{
  size_t len;
  const auto text = luaL_checklstring(L, 1, &len);
  uint64_t init = luaL_optinteger(L, 2, 0);
  const bool sixtyfourbit = lua_toboolean(L, 3);
  uint32_t pc = init & 0xffffffff;
  uint32_t pb = sixtyfourbit ? (init >> 32) : 0;
  soup::lookup3::hashlittle2(text, len, pc, pb);
  if (sixtyfourbit) {
    lua_pushinteger(L, ((uint64_t)pb << 32) | pc);
  }
  else {
    lua_pushinteger(L, pc);
  }
  return 1;
}


static int crc32(lua_State *L)
{
  size_t len;
  const auto text = luaL_checklstring(L, 1, &len);
  const auto hash = soup::crc32::hash((const uint8_t*)text, len, (uint32_t)luaL_optinteger(L, 2, 0));
  lua_pushinteger(L, hash);
  return 1;
}


static int crc32c(lua_State *L)
{
  size_t len;
  const auto text = luaL_checklstring(L, 1, &len);
  const auto hash = soup::crc32c::hash((const uint8_t*)text, len, (uint32_t)luaL_optinteger(L, 2, 0));
  lua_pushinteger(L, hash);
  return 1;
}


// The hashing function used inside Lua. Honorary addition.
// Basically a slightly different DJB2.
static int lua(lua_State *L)
{
  size_t l;
  const auto text = luaL_checklstring(L, 1, &l);
  const auto hash = luaS_hash(text, l, (unsigned int)luaL_optinteger(L, 2, 0));
  lua_pushinteger(L, hash);
  return 1;
}


template <typename T>
static int l_hashwithdigest (lua_State *L) {
  size_t l;
  const char *text = luaL_checklstring(L, 1, &l);
  const bool binary = lua_istrue(L, 2);

  typename T::State st;
  st.append(text, l);
  st.finalise();

  char shrtbuf[LUAI_MAXSHORTLEN];
  if (binary) {
    char *out = plutoS_prealloc(L, shrtbuf, T::DIGEST_BYTES);
    st.getDigest(reinterpret_cast<uint8_t*>(out));
    plutoS_commit(L, out, T::DIGEST_BYTES);
  }
  else {
    uint8_t digest[T::DIGEST_BYTES];
    st.getDigest(digest);

    char *out = plutoS_prealloc(L, shrtbuf, T::DIGEST_BYTES * 2);
    soup::string::bin2hexAt(out, (const char*)digest, sizeof(digest), soup::string::charset_hex_lower);
    plutoS_commit(L, out, T::DIGEST_BYTES * 2);
  }
  return 1;
}


template <typename State>
static int l_hmac_aux (lua_State *L) {
  size_t keylen, datalen;
  const char *key = luaL_checklstring(L, 2, &keylen);
  const char *data = luaL_checklstring(L, 3, &datalen);
  const bool binary = lua_istrue(L, 4);

  State st(key, keylen);
  st.append(data, datalen);
  st.finalise();

  char shrtbuf[LUAI_MAXSHORTLEN];
  if (binary) {
    char *out = plutoS_prealloc(L, shrtbuf, State::Hash::DIGEST_BYTES);
    st.getDigest(reinterpret_cast<uint8_t*>(out));
    plutoS_commit(L, out, State::Hash::DIGEST_BYTES);
  }
  else {
    uint8_t digest[State::Hash::DIGEST_BYTES];
    st.getDigest(digest);

    char *out = plutoS_prealloc(L, shrtbuf, State::Hash::DIGEST_BYTES * 2);
    soup::string::bin2hexAt(out, (const char*)digest, sizeof(digest), soup::string::charset_hex_lower);
    plutoS_commit(L, out, State::Hash::DIGEST_BYTES * 2);
  }
  return 1;
}


static int l_hmac (lua_State *L) {
  const char *hash_algo = luaL_checkstring(L, 1);
  if (strcmp(hash_algo, "sha1") == 0) {
    return l_hmac_aux<soup::sha1::HmacState>(L);
  }
  if (strcmp(hash_algo, "sha256") == 0) {
    return l_hmac_aux<soup::sha256::HmacState>(L);
  }
  if (strcmp(hash_algo, "sha384") == 0) {
    return l_hmac_aux<soup::sha384::HmacState>(L);
  }
  if (strcmp(hash_algo, "sha512") == 0) {
    return l_hmac_aux<soup::sha512::HmacState>(L);
  }
  luaL_error(L, "unknown hash algorithm: %s", hash_algo);
}


static int random(lua_State *L) {
  lua_Integer low;
  lua_Integer up = 0;
  switch (lua_gettop(L)) {
    case 0: {
      break;
    }
    case 1: {
      low = 1;
      up = luaL_checkinteger(L, 1);
      break;
    }
    case 2: {
      low = luaL_checkinteger(L, 1);
      up = luaL_checkinteger(L, 2);
      break;
    }
    default: luaL_error(L, "wrong number of arguments");
  }
  if (up == 0) {
    lua_pushinteger(L, static_cast<lua_Integer>(soup::FastHardwareRng::generate64()));
  }
  else {
    luaL_argcheck(L, low <= up, 1, "interval is empty");
    soup::FastHardwareRng rng;
    std::uniform_int_distribution<lua_Integer> dist(low, up);
    lua_pushinteger(L, dist(rng));
  }
  return 1;
}


void pushbigint (lua_State *L, soup::Bigint x);
soup::Bigint* checkbigint (lua_State *L, int i);


static int generatekeypair (lua_State *L) {
  auto type = luaL_checkstring(L, 1);
  if (strcmp(type, "rsa") == 0) {
    auto bits = (int)luaL_checkinteger(L, 2);
    auto kp = soup::RsaKeypair::generate(bits < 0 ? bits * -1 : bits, bits < 0);
    lua_newtable(L);
    lua_pushliteral(L, "n");
    pushbigint(L, std::move(kp.n));
    lua_settable(L, -3);
    lua_pushliteral(L, "e");
    pushbigint(L, std::move(kp.e));
    lua_settable(L, -3);
    lua_newtable(L);
    lua_pushliteral(L, "p");
    pushbigint(L, std::move(kp.p));
    lua_settable(L, -3);
    lua_pushliteral(L, "q");
    pushbigint(L, std::move(kp.q));
    lua_settable(L, -3);
    return 2;
  }
  if (strcmp(type, "curve25519") == 0) {
    uint8_t priv[soup::Curve25519::KEY_SIZE];
    uint8_t pub[soup::Curve25519::KEY_SIZE];
    soup::Curve25519::generatePrivate(priv);
    soup::Curve25519::derivePublic(pub, priv);
    lua_pushlstring(L, (const char*)pub, sizeof(pub));
    lua_pushlstring(L, (const char*)priv, sizeof(priv));
    return 2;
  }
  luaL_error(L, "Unknown type");
}


static int exportkey (lua_State *L) {
  const char *format = luaL_checkstring(L, 2);
  if (strcmp(format, "pem") == 0) {
    luaL_checktype(L, 1, LUA_TTABLE);
    soup::Bigint *p = lua_getfield(L, 1, "p") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (p) lua_pop(L, 1);
    soup::Bigint *q = lua_getfield(L, 1, "q") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (q) lua_pop(L, 1);
    if (p && q) {
      pluto_pushstring(L, soup::RsaPrivateKey::fromPrimes(*p, *q).toPem());
      return 1;
    }
    else luaL_error(L, "Invalid private key");
  }
  else luaL_error(L, "Unknown format");
}


static int importkey (lua_State *L) {
  const char *format = luaL_checkstring(L, 2);
  if (strcmp(format, "pem") == 0) {
    auto priv = soup::RsaPrivateKey::fromPem(pluto_checkstring(L, 1));
    lua_newtable(L);
    lua_pushliteral(L, "p");
    pushbigint(L, std::move(priv.p));
    lua_settable(L, -3);
    lua_pushliteral(L, "q");
    pushbigint(L, std::move(priv.q));
    lua_settable(L, -3);
    return 1;
  }
  else luaL_error(L, "Unknown format");
}


static int derive (lua_State *L) {
  const char *ciphersuite = luaL_checkstring(L, 1);
  if (strcmp(ciphersuite, "rsa") == 0) {
    soup::Bigint *p = lua_getfield(L, 2, "p") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (p) lua_pop(L, 1);
    soup::Bigint *q = lua_getfield(L, 2, "q") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (q) lua_pop(L, 1);
    if (l_likely(p && q)) {
      lua_newtable(L);
      lua_pushliteral(L, "n");
      pushbigint(L, *p * *q);
      lua_settable(L, -3);
      lua_pushliteral(L, "e");
      pushbigint(L, soup::RsaPublicKey::E_PREF);
      lua_settable(L, -3);
      return 1;
    }
    else luaL_error(L, "Invalid private key");
  }
  else if (strcmp(ciphersuite, "curve25519") == 0) {
    size_t priv_len;
    const char *priv = luaL_checklstring(L, 2, &priv_len);
    if (l_unlikely(priv_len != soup::Curve25519::KEY_SIZE)) {
      luaL_error(L, "Invalid private key");
    }
    uint8_t prepared_priv[soup::Curve25519::KEY_SIZE];
    memcpy(prepared_priv, priv, soup::Curve25519::KEY_SIZE);
    soup::Curve25519::prepare(prepared_priv);
    uint8_t pub[soup::Curve25519::KEY_SIZE];
    soup::Curve25519::derivePublic(pub, prepared_priv);
    lua_pushlstring(L, (const char*)pub, sizeof(pub));
    return 1;
  }
  else luaL_error(L, "Unknown ciphersuite");
}


// Without this, Pluto compiled with MSVC would crash when running:
// assert(not pcall(require"crypto".encrypt, "abc", "aes-ecb-pkcs7", "abc"))
// assert(not pcall(require"crypto".decrypt, "abc", "aes-ecb-pkcs7", "abc"))
#if defined(_MSC_VER) && !defined(__clang__)
#define MSVC_NO_INLINE __declspec(noinline)
#else
#define MSVC_NO_INLINE
#endif

template <typename Hash>
static MSVC_NO_INLINE void rsa_priv_encrypt_oaep (std::string& data, soup::Bigint* p, soup::Bigint* q, const char* label_data, size_t label_size) {
  auto priv = soup::RsaPrivateKey::fromPrimes(*p, *q);
  data = priv.padOaep<Hash>(data, label_data, label_size);
  data = priv.encryptUnpadded(data).toBinary();
}

static MSVC_NO_INLINE void rsa_priv_encrypt_pkcs1 (std::string& data, soup::Bigint* p, soup::Bigint* q) {
  data = soup::RsaPrivateKey::fromPrimes(*p, *q).encryptPkcs1(std::move(data)).toBinary();
}

static MSVC_NO_INLINE void rsa_priv_encrypt_raw (std::string& data, soup::Bigint* p, soup::Bigint* q) {
  data = soup::RsaPrivateKey::fromPrimes(*p, *q).encryptUnpadded(std::move(data)).toBinary();
}

template <typename Hash>
static MSVC_NO_INLINE void rsa_pub_encrypt_oaep (std::string& data, soup::Bigint* n, soup::Bigint* e, const char* label_data, size_t label_size) {
  auto pub = soup::RsaPublicKey(*n, *e);
  data = pub.padOaep<Hash>(data, label_data, label_size);
  data = pub.encryptUnpadded(data).toBinary();
}

static MSVC_NO_INLINE void rsa_pub_encrypt_pkcs1 (std::string& data, soup::Bigint* n, soup::Bigint* e) {
  data = soup::RsaPublicKey(*n, *e).encryptPkcs1(std::move(data)).toBinary();
}

static MSVC_NO_INLINE void rsa_pub_encrypt_raw (std::string& data, soup::Bigint* n, soup::Bigint* e) {
  data = soup::RsaPublicKey(*n, *e).encryptUnpadded(std::move(data)).toBinary();
}

static int l_encrypt (lua_State *L) {
  size_t mode_len;
  const char *mode = luaL_checklstring(L, 2, &mode_len);
  if (mode_len >= 7 && memcmp(mode, "aes-", 4) == 0) {
    size_t data_len;
    const char *in_data = luaL_checklstring(L, 1, &data_len);

    const char *aadata = NULL;  /* for AEAD ciphers */
    size_t aadata_len;
    const char *key;
    size_t key_len;
    const char *iv = NULL;
    size_t iv_len;
    if (memcmp(&mode[4], "cbc", 3) == 0 || memcmp(&mode[4], "cfb", 3) == 0) {
      key = luaL_checklstring(L, 3, &key_len);
      iv = luaL_checklstring(L, 4, &iv_len);
    }
    else if (memcmp(&mode[4], "ecb", 3) == 0) {
      key = luaL_checklstring(L, 3, &key_len);
    }
    else if (memcmp(&mode[4], "gcm", 3) == 0) {
      aadata = luaL_checklstring(L, 3, &aadata_len);
      key = luaL_checklstring(L, 4, &key_len);
      iv = luaL_checklstring(L, 5, &iv_len);
    }
    else {
      luaL_error(L, "Unknown mode");
    }
    if (key_len != 16 && key_len != 24 && key_len != 32) {
      luaL_error(L, "Key length must be 16, 24, or 32 bytes for 128, 192, or 256-bit AES, respectively.");
    }
    if (!aadata && iv && iv_len != 16) {
      luaL_error(L, "IV must be 16 bytes");
    }

    char pad_size = 0;
    if (mode_len != 7) {
      if (!aadata && mode_len == 13 && memcmp(&mode[7], "-pkcs7", 6) == 0) {
        size_t next_aligned_size = ((data_len / 16) + 1) * 16;
        pad_size = static_cast<char>(next_aligned_size - data_len);
      }
      else {
        luaL_error(L, "Unknown mode");
      }
    }
    char shrtbuf[LUAI_MAXSHORTLEN];
    char *data = reinterpret_cast<char*>(plutoS_prealloc(L, shrtbuf, data_len + pad_size));
    memcpy(data, in_data, data_len);
    for (size_t i = data_len; i != data_len + pad_size; ++i) {
      data[i] = pad_size;
    }
    data_len += pad_size;

    uint8_t tag[16];
    if (memcmp(&mode[4], "cbc", 3) == 0) {
      soup::aes::cbcEncrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv)
      );
    }
    else if (memcmp(&mode[4], "cfb", 3) == 0) {
      soup::aes::cfbEncrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv)
      );
    }
    else if (memcmp(&mode[4], "ecb", 3) == 0) {
      soup::aes::ecbEncrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len
      );
    }
    else if (memcmp(&mode[4], "gcm", 3) == 0) {
      soup::aes::gcmEncrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(aadata), aadata_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv), iv_len,
        tag
      );
    }

    plutoS_commit(L, data, data_len);
    if (aadata) {
      lua_remove(L, -2);
      lua_pushlstring(L, reinterpret_cast<const char*>(tag), 16);
      return 2;
    }
    return 1;
  }
  else if (mode_len >= 3 && memcmp(mode, "rsa", 3) == 0) {
    luaL_checktype(L, 3, LUA_TTABLE);
    soup::Bigint *n = lua_getfield(L, 3, "n") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (n) lua_pop(L, 1);
    soup::Bigint *e = lua_getfield(L, 3, "e") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (e) lua_pop(L, 1);
    soup::Bigint *p = lua_getfield(L, 3, "p") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (p) lua_pop(L, 1);
    soup::Bigint *q = lua_getfield(L, 3, "q") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (q) lua_pop(L, 1);
    if (p && q) {  /* private key? */
      std::string data = pluto_checkstring(L, 1);
      size_t label_size = 0;
      const char* label_data = "";
      if (!lua_isnoneornil(L, 4)) {
        label_data = luaL_checklstring(L, 4, &label_size);
      }
      bool fail = false;
      try {
        if (strcmp(mode, "rsa-sha1") == 0) {
          rsa_priv_encrypt_oaep<soup::sha1>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha256") == 0) {
          rsa_priv_encrypt_oaep<soup::sha256>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha384") == 0) {
          rsa_priv_encrypt_oaep<soup::sha384>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha512") == 0) {
          rsa_priv_encrypt_oaep<soup::sha512>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-pkcs1") == 0) {
          rsa_priv_encrypt_pkcs1(data, p, q);
        }
        else {
          rsa_priv_encrypt_raw(data, p, q);
        }
      }
      catch (const std::exception&) {  /* Either "Assertion failed" or "Modular multiplicative inverse does not exist as the numbers are not coprime" */
        data.clear(); data.shrink_to_fit();
        fail = true;
      }
      if (l_unlikely(fail))
        luaL_error(L, "Invalid private key");
      pluto_pushstring(L, data);
      return 1;
    }
    else if (n && e) {  /* public key? */
      std::string data = pluto_checkstring(L, 1);
      size_t label_size = 0;
      const char* label_data = "";
      if (!lua_isnoneornil(L, 4)) {
        label_data = luaL_checklstring(L, 4, &label_size);
      }
      if (strcmp(mode, "rsa-sha1") == 0) {
        rsa_pub_encrypt_oaep<soup::sha1>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha256") == 0) {
        rsa_pub_encrypt_oaep<soup::sha256>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha384") == 0) {
        rsa_pub_encrypt_oaep<soup::sha384>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha512") == 0) {
        rsa_pub_encrypt_oaep<soup::sha512>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-pkcs1") == 0) {
        rsa_pub_encrypt_pkcs1(data, n, e);
      }
      else {
        rsa_pub_encrypt_raw(data, n, e);
      }
      pluto_pushstring(L, data);
      return 1;
    }
    else luaL_error(L, "Invalid key");
  }
  else luaL_error(L, "Unknown mode");
}

template <typename Hash>
[[nodiscard]] static MSVC_NO_INLINE bool rsa_priv_decrypt_oaep (std::string& data, soup::Bigint* p, soup::Bigint* q, const char* label_data, size_t label_size) {
  auto priv = soup::RsaPrivateKey::fromPrimes(*p, *q);
  const auto k = priv.getMaxUnpaddedMessageBytes();
  data = priv.modPow(soup::Bigint::fromBinary(data)).toBinary(k);
  return priv.unpadOaep<Hash>(data, label_data, label_size);
}

static MSVC_NO_INLINE void rsa_priv_decrypt_pkcs1 (std::string& data, soup::Bigint* p, soup::Bigint* q) {
  data = soup::RsaPrivateKey::fromPrimes(*p, *q).decryptPkcs1(soup::Bigint::fromBinary(data));
}

static MSVC_NO_INLINE void rsa_priv_decrypt_raw (std::string& data, soup::Bigint* p, soup::Bigint* q) {
  data = soup::RsaPrivateKey::fromPrimes(*p, *q).decryptUnpadded(soup::Bigint::fromBinary(data));
}

template <typename Hash>
[[nodiscard]] static MSVC_NO_INLINE bool rsa_pub_decrypt_oaep (std::string& data, soup::Bigint* n, soup::Bigint* e, const char* label_data, size_t label_size) {
  auto pub = soup::RsaPublicKey(*n, *e);
  const auto k = pub.getMaxUnpaddedMessageBytes();
  data = pub.modPow(soup::Bigint::fromBinary(data)).toBinary(k);
  return pub.unpadOaep<Hash>(data, label_data, label_size);
}

static MSVC_NO_INLINE void rsa_pub_decrypt_pkcs1 (std::string& data, soup::Bigint* n, soup::Bigint* e) {
  data = soup::RsaPublicKey(*n, *e).decryptPkcs1(soup::Bigint::fromBinary(data));
}

static MSVC_NO_INLINE void rsa_pub_decrypt_raw (std::string& data, soup::Bigint* n, soup::Bigint* e) {
  data = soup::RsaPublicKey(*n, *e).decryptUnpadded(soup::Bigint::fromBinary(data));
}

static int l_decrypt (lua_State *L) {
  size_t mode_len;
  const char *mode = luaL_checklstring(L, 2, &mode_len);
  if (mode_len >= 7 && memcmp(mode, "aes-", 4) == 0) {
    size_t data_len;
    const char *in_data = luaL_checklstring(L, 1, &data_len);

    const char *aadata = NULL;  /* for AEAD ciphers */
    size_t aadata_len;
    const char *key;
    size_t key_len;
    const char *iv = NULL;
    size_t iv_len;
    const char *tag;  /* for AEAD ciphers */
    if (memcmp(&mode[4], "cbc", 3) == 0 || memcmp(&mode[4], "cfb", 3) == 0) {
      key = luaL_checklstring(L, 3, &key_len);
      iv = luaL_checklstring(L, 4, &iv_len);
    }
    else if (memcmp(&mode[4], "ecb", 3) == 0) {
      key = luaL_checklstring(L, 3, &key_len);
    }
    else if (memcmp(&mode[4], "gcm", 3) == 0) {
      aadata = luaL_checklstring(L, 3, &aadata_len);
      key = luaL_checklstring(L, 4, &key_len);
      iv = luaL_checklstring(L, 5, &iv_len);
      size_t tag_len;
      tag = luaL_checklstring(L, 6, &tag_len);
      if (tag_len != 16) {
        luaL_error(L, "Authentication Tag must be 16 bytes");
      }
    }
    else {
      luaL_error(L, "Unknown mode");
    }
    if (key_len != 16 && key_len != 24 && key_len != 32) {
      luaL_error(L, "Key length must be 16, 24, or 32 bytes for 128, 192, or 256-bit AES, respectively.");
    }
    if (!aadata && iv && iv_len != 16) {
      luaL_error(L, "IV must be 16 bytes");
    }

    bool pkcs7 = false;
    if (mode_len != 7) {
      if (!aadata && mode_len == 13 && memcmp(&mode[7], "-pkcs7", 6) == 0) {
        pkcs7 = true;
      }
      else {
        luaL_error(L, "Unknown mode");
      }
    }

    char shrtbuf[LUAI_MAXSHORTLEN];
    char *data;
    if (pkcs7) {  /* data_len will shrink? */
      data = reinterpret_cast<char*>(lua_newuserdata(L, data_len));
    }
    else {  /* data_len will not change? */
      data = plutoS_prealloc(L, shrtbuf, data_len);
    }
    memcpy(data, in_data, data_len);

    if (memcmp(&mode[4], "cbc", 3) == 0) {
      soup::aes::cbcDecrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv)
      );
    }
    else if (memcmp(&mode[4], "cfb", 3) == 0) {
      soup::aes::cfbDecrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv)
      );
    }
    else if (memcmp(&mode[4], "ecb", 3) == 0) {
      soup::aes::ecbDecrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(key), key_len
      );
    }
    else if (memcmp(&mode[4], "gcm", 3) == 0) {
      if (!soup::aes::gcmDecrypt(
        reinterpret_cast<uint8_t*>(data), data_len,
        reinterpret_cast<const uint8_t*>(aadata), aadata_len,
        reinterpret_cast<const uint8_t*>(key), key_len,
        reinterpret_cast<const uint8_t*>(iv), iv_len,
        reinterpret_cast<const uint8_t*>(tag)
      )) {
        luaL_error(L, "AES-GCM authentication failed");
      }
    }

    if (pkcs7) {
      char pad_size = data[data_len - 1];
      if (l_unlikely(pad_size < 1 || pad_size > 16)) {
        luaL_error(L, "Unpadding failed");
      }
      for (auto i = pad_size; i; --i) {
        if (l_unlikely(data[--data_len] != pad_size)) {
          luaL_error(L, "Unpadding failed");
        }
      }
      lua_pushlstring(L, data, data_len);
    }
    else {
      plutoS_commit(L, data, data_len);
    }
    return 1;
  }
  else if (mode_len >= 3 && memcmp(mode, "rsa", 3) == 0) {
    luaL_checktype(L, 3, LUA_TTABLE);
    soup::Bigint *n = lua_getfield(L, 3, "n") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (n) lua_pop(L, 1);
    soup::Bigint *e = lua_getfield(L, 3, "e") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (e) lua_pop(L, 1);
    soup::Bigint *p = lua_getfield(L, 3, "p") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (p) lua_pop(L, 1);
    soup::Bigint *q = lua_getfield(L, 3, "q") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (q) lua_pop(L, 1);
    if (p && q) {  /* private key? */
      std::string data = pluto_checkstring(L, 1);
      size_t label_size = 0;
      const char* label_data = "";
      if (!lua_isnoneornil(L, 4)) {
          label_data = luaL_checklstring(L, 4, &label_size);
      }
      bool invalidkey = false;
      bool padok = true;
      try {
        if (strcmp(mode, "rsa-sha1") == 0) {
          padok = rsa_priv_decrypt_oaep<soup::sha1>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha256") == 0) {
          padok = rsa_priv_decrypt_oaep<soup::sha256>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha384") == 0) {
          padok = rsa_priv_decrypt_oaep<soup::sha384>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-sha512") == 0) {
          padok = rsa_priv_decrypt_oaep<soup::sha512>(data, p, q, label_data, label_size);
        }
        else if (strcmp(mode, "rsa-pkcs1") == 0) {
          rsa_priv_decrypt_pkcs1(data, p, q);
        }
        else {
          rsa_priv_decrypt_raw(data, p, q);
        }
      }
      catch (const std::exception&) {  /* Either "Assertion failed" or "Modular multiplicative inverse does not exist as the numbers are not coprime" */
        data.clear(); data.shrink_to_fit();
        invalidkey = true;
      }
      if (l_unlikely(invalidkey))
        luaL_error(L, "Invalid private key");
      if (!padok) {
        data.clear(); data.shrink_to_fit();
        luaL_error(L, "Unpadding failed");
      }
      pluto_pushstring(L, data);
      return 1;
    }
    else if (n && e) {  /* public key? */
      std::string data = pluto_checkstring(L, 1);
      size_t label_size = 0;
      const char* label_data = "";
      if (!lua_isnoneornil(L, 4)) {
          label_data = luaL_checklstring(L, 4, &label_size);
      }
      bool padok = true;
      if (strcmp(mode, "rsa-sha1") == 0) {
        padok = rsa_pub_decrypt_oaep<soup::sha1>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha256") == 0) {
        padok = rsa_pub_decrypt_oaep<soup::sha256>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha384") == 0) {
        padok = rsa_pub_decrypt_oaep<soup::sha384>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-sha512") == 0) {
        padok = rsa_pub_decrypt_oaep<soup::sha512>(data, n, e, label_data, label_size);
      }
      else if (strcmp(mode, "rsa-pkcs1") == 0) {
        rsa_pub_decrypt_pkcs1(data, n, e);
      }
      else {
        rsa_pub_decrypt_raw(data, n, e);
      }
      if (!padok)
        luaL_error(L, "Unpadding failed");
      pluto_pushstring(L, data);
      return 1;
    }
    else luaL_error(L, "Invalid key");
  }
  else luaL_error(L, "Unknown mode");
}


static int l_sign (lua_State *L) {
  const char *mode = luaL_checkstring(L, 2);
  if (strcmp(mode, "rsa-sha1") == 0 || strcmp(mode, "rsa-sha256") == 0) {
    luaL_checktype(L, 3, LUA_TTABLE);
    soup::Bigint *p = lua_getfield(L, 3, "p") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (p) lua_pop(L, 1);
    soup::Bigint *q = lua_getfield(L, 3, "q") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (q) lua_pop(L, 1);
    if (p && q) {
      std::string data = pluto_checkstring(L, 1);
      bool fail = false;
      try {
        if (strcmp(mode, "rsa-sha1") == 0) {
          data = soup::RsaPrivateKey::fromPrimes(*p, *q).sign<soup::sha1>(data).toBinary();
        }
        else {
          data = soup::RsaPrivateKey::fromPrimes(*p, *q).sign<soup::sha256>(data).toBinary();
        }
      }
      catch (const std::exception&) {  /* Either "Assertion failed" or "Modular multiplicative inverse does not exist as the numbers are not coprime" */
        data.clear(); data.shrink_to_fit();
        fail = true;
      }
      if (l_unlikely(fail))
        luaL_error(L, "Invalid private key");
      pluto_pushstring(L, data);
      return 1;
    }
    else luaL_error(L, "Invalid private key");
  }
  else luaL_error(L, "Unknown mode");
}


static int l_verify (lua_State *L) {
  const char *mode = luaL_checkstring(L, 2);
  if (strcmp(mode, "rsa-sha1") == 0 || strcmp(mode, "rsa-sha256") == 0) {
    luaL_checktype(L, 3, LUA_TTABLE);
    soup::Bigint *n = lua_getfield(L, 3, "n") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (n) lua_pop(L, 1);
    soup::Bigint *e = lua_getfield(L, 3, "e") == LUA_TUSERDATA ? checkbigint(L, -1) : nullptr; if (e) lua_pop(L, 1);
    if (n && e) {
      std::string data = pluto_checkstring(L, 1);
      std::string sig = pluto_checkstring(L, 4);
      if (strcmp(mode, "rsa-sha1") == 0) {
        lua_pushboolean(L, soup::RsaPublicKey(*n, *e).verify<soup::sha1>(data, soup::Bigint::fromBinary(sig)));
      }
      else {
        lua_pushboolean(L, soup::RsaPublicKey(*n, *e).verify<soup::sha256>(data, soup::Bigint::fromBinary(sig)));
      }
      return 1;
    }
    else luaL_error(L, "Invalid public key");
  }
  else luaL_error(L, "Unknown mode");
}


static int l_x25519 (lua_State *L) {
  size_t priv_len, pub_len;
  const char *priv = luaL_checklstring(L, 1, &priv_len);
  if (l_unlikely(priv_len != soup::Curve25519::KEY_SIZE)) {
    luaL_error(L, "Invalid private key");
  }
  const char *pub = luaL_checklstring(L, 2, &pub_len);
  if (l_unlikely(pub_len != soup::Curve25519::KEY_SIZE)) {
    luaL_error(L, "Invalid public key");
  }
  uint8_t prepared_priv[soup::Curve25519::KEY_SIZE];
  memcpy(prepared_priv, priv, soup::Curve25519::KEY_SIZE);
  soup::Curve25519::prepare(prepared_priv);
  uint8_t shared_secret[soup::Curve25519::SHARED_SIZE];
  soup::Curve25519::x25519(shared_secret, prepared_priv, (const uint8_t*)pub);
  lua_pushlstring(L, (const char*)shared_secret, sizeof(shared_secret));
  return 1;
}


static int l_adler32 (lua_State *L) {
  size_t size;
  const char *data = luaL_checklstring(L, 1, &size);
  lua_pushinteger(L, soup::adler32::hash(data, size));
  return 1;
}


size_t posrelatI (lua_Integer pos, size_t len);
static int l_decompress (lua_State *L) {
  size_t size;
  const char *data = luaL_checklstring(L, 1, &size);
  const char *algo = "deflate";
  size_t offset = 0;
  size_t max_decompressed_size = -1;
  switch (lua_gettop(L)) {
    case 1: {  /* (data) */
      break;
    }
    case 2: {  /* (data, max_decompressed_size) or (data, algorithm) */
      if (lua_type(L, 2) == LUA_TSTRING) {
        algo = lua_tostring(L, 2);
      }
      else {
        max_decompressed_size = luaL_optinteger(L, 2, -1);
      }
      break;
    }
    case 3: {  /* (data, offset, max_decompressed_size) or (data, algorithm, max_decompressed_size) */
      if (lua_type(L, 2) == LUA_TSTRING) {
        algo = lua_tostring(L, 2);
        max_decompressed_size = luaL_optinteger(L, 3, -1);
      }
      else {
        offset = posrelatI(luaL_checkinteger(L, 2), size) - 1;
        max_decompressed_size = luaL_optinteger(L, 3, -1);
      }
      break;
    }
    case 4: {  /* (data, algorithm, offset, max_decompressed_size) */
      algo = luaL_checkstring(L, 2);
      offset = posrelatI(luaL_checkinteger(L, 3), size) - 1;
      max_decompressed_size = luaL_optinteger(L, 4, -1);
      break;
    }
    default: luaL_error(L, "wrong number of arguments");
  }

  if (l_unlikely(offset > size)) {
    luaL_error(L, "offset out of range");
  }
  data += offset;
  size -= offset;

  if (strcmp(algo, "lzf") == 0) {
    if (max_decompressed_size == -1) {
      max_decompressed_size = soup::lzf::getMaxDecompressedSize(data, static_cast<unsigned int>(size));
    }
    auto buffer = lua_newuserdata(L, max_decompressed_size);
    if (auto decompressed_size = soup::lzf::decompress(data, static_cast<unsigned int>(size), buffer, static_cast<unsigned int>(max_decompressed_size))) {
      lua_pushlstring(L, static_cast<char*>(buffer), decompressed_size);
      return 1;
    }
    return luaL_error(L, "failed to decompress string");
  }

  if (strcmp(algo, "gzip") == 0) {
    soup::deflate::gzFooter f;
    if (l_unlikely(!soup::deflate::gzReadFooter(data, size, f))) {
      luaL_error(L, "invalid gzip data");
    }
    char shrtbuf[LUAI_MAXSHORTLEN];
    char* buffer = plutoS_prealloc(L, shrtbuf, f.uncompressed_size);
    size_t uncompressed_size = f.uncompressed_size;
    soup::deflate::ChecksumState checksum_state;
    /*const size_t compressed_size =*/ soup::deflate::decompress(data, size, buffer, uncompressed_size, checksum_state);
    if (l_unlikely(uncompressed_size != f.uncompressed_size)) {
      luaL_error(L, "invalid gzip data");
    }
    plutoS_commit(L, buffer, f.uncompressed_size);
    lua_pushboolean(L, checksum_state == soup::deflate::CHKSUM_PASS);  /* compressed_size must be known in advance, and checksum_present is always true */
    return 2;
  }

  if (l_unlikely(strcmp(algo, "deflate") != 0)) {
    luaL_error(L, "unknown algorithm");
  }
  if (max_decompressed_size == -1) {
    max_decompressed_size = soup::deflate::getMaxDecompressedSize(data, size);
  }
  soup::deflate::DecompressResult res;  /* trivially deconstructable as long as `res.decompressed.empty()` */
  bool err = false;
  try {
    res = soup::deflate::decompress(data, size, max_decompressed_size);
  }
  catch (const std::exception& /*e*/) {
    /* e.what() would be "string too long" */
    err = true;
  }
  if (l_unlikely(err)) {
    luaL_error(L, "max_decompressed_size exceeds available memory");
  }
  pluto_pushstring(L, res.decompressed);
  lua_newtable(L);
  lua_pushliteral(L, "compressed_size");
  lua_pushinteger(L, res.compressed_size);
  lua_settable(L, -3);
  lua_pushliteral(L, "checksum_present");
  lua_pushboolean(L, res.checksum_state != soup::deflate::CHKSUM_NONE);
  lua_settable(L, -3);
  lua_pushliteral(L, "checksum_mismatch");
  lua_pushboolean(L, res.checksum_state == soup::deflate::CHKSUM_FAIL);
  lua_settable(L, -3);
  return 2;
}


static int l_compress (lua_State *L) {
  size_t size;
  const char *data = luaL_checklstring(L, 1, &size);
  const char *algo = luaL_checkstring(L, 2);

  if (strcmp(algo, "lzf") == 0) {
    auto buffer_size = soup::lzf::getMaxCompressedSize(data, static_cast<unsigned int>(size));
    auto buffer = lua_newuserdata(L, buffer_size);
    if (auto compressed_size = soup::lzf::compress(data, static_cast<unsigned int>(size), buffer, static_cast<unsigned int>(buffer_size))) {
      lua_pushlstring(L, static_cast<char*>(buffer), compressed_size);
      return 1;
    }
    return luaL_error(L, "compression failed");
  }

  soup::deflate::WrapperType wt = soup::deflate::WT_DEFLATE;
  if (strcmp(algo, "gzip") == 0) {
    wt = soup::deflate::WT_GZIP;
  }
  else if (strcmp(algo, "zlib") == 0) {
    wt = soup::deflate::WT_ZLIB;
  }
  else if (strcmp(algo, "deflate") != 0) {
    luaL_error(L, "unknown algorithm");
  }
  uint_fast8_t level = luaL_optinteger(L, 3, 6) & 0xff;
  if (level == 0) {
    char shrtbuf[LUAI_MAXSHORTLEN];
    size_t out_size = soup::deflate::encodeUncompressed_size(size, wt);
    char *out = plutoS_prealloc(L, shrtbuf, out_size);
    soup::deflate::encodeUncompressed(data, size, out, wt);
    plutoS_commit(L, out, out_size);
  }
  else {
    bool err = false;
    try {
      pluto_pushstring(L, soup::deflate::compress(data, size, level, wt));
    }
    catch (const std::exception&) {
      plutoL_preperror(L, "compression failed");
      err = true;
    }
    if (l_unlikely(err)) {
      lua_error(L);
    }
  }
  return 1;
}


static int l_ripemd160 (lua_State *L) {
  size_t size;
  const char *data = luaL_checklstring(L, 1, &size);
  const bool binary = lua_istrue(L, 2);
  auto digest = soup::ripemd160(data, size);
  if (!binary) {
    digest = soup::string::bin2hexLower(digest);
  }
  pluto_pushstring(L, digest);
  return 1;
}


static const luaL_Reg funcs_crypto[] = {
  {"random", random},
  {"sha1", l_hashwithdigest<soup::sha1>},
  {"sha256", l_hashwithdigest<soup::sha256>},
  {"sha384", l_hashwithdigest<soup::sha384>},
  {"sha512", l_hashwithdigest<soup::sha512>},
  {"hmac", l_hmac},
  {"lua", lua},
  {"crc32", crc32},
  {"crc32c", crc32c},
  {"lookup3", lookup3},
  {"md5", l_hashwithdigest<soup::md5>},
  {"whirlpool", l_hashwithdigest<soup::whirlpool>},
  {"sdbm", sdbm},
  {"djb2", djb2},
  {"superfasthash", superfasthash},
  {"murmur2neutral", murmur2neutral},
  {"murmur64b", murmur64b},
  {"murmur64a", murmur64a},
  {"murmur2a", murmur2a},
  {"murmur2", murmur2},
  {"murmur1", murmur1},
  {"times33", times33},
  {"joaat", joaat},
  {"fnv1a32", fnv1a32},
  {"fnv1a", fnv1a},
  {"fnv1", fnv1},
  {"generatekeypair", generatekeypair},
  {"exportkey", exportkey},
  {"importkey", importkey},
  {"derive", derive},
  {"encrypt", l_encrypt},
  {"decrypt", l_decrypt},
  {"sign", l_sign},
  {"verify", l_verify},
  {"x25519", l_x25519},
  {"adler32", l_adler32},
  {"decompress", l_decompress},
  {"compress", l_compress},
  {"ripemd160", l_ripemd160},
  {NULL, NULL}
};

PLUTO_NEWLIB(crypto)

