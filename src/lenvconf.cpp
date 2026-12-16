#define LUA_LIB
#include "lualib.h"
#include "lstate.h"

static int coloredoutput (lua_State *L) {
  const bool oldv = L->l_G->colored_output;
  const bool newv = (lua_gettop(L) >= 1 ? lua_toboolean(L, 1) : oldv);
  L->l_G->colored_output = newv;
  lua_pushboolean(L, oldv);
  return 1;
}

static int setcompatibilitymode (lua_State *L) {
  L->l_G->setCompatibilityMode(lua_toboolean(L, 1));
  return 0;
}

static int shorterrors (lua_State *L) {
#if defined(PLUTO_SHORT_ERRORS)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static int utf8names (lua_State *L) {
#if !defined(PLUTO_NO_UTF8)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static int tablemt (lua_State *L) {
#if !defined(PLUTO_NO_DEFAULT_TABLE_METATABLE)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static int paranoidcompat (lua_State *L) {
#if defined(PLUTO_PARANOID_KEYWORD_DETECTION)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static int mutloopkeys (lua_State *L) {
#if defined(PLUTO_COMPAT_MUT_LOOP_KEYS)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static int canloadbytecode (lua_State *L) {
#if !defined(PLUTO_DISABLE_COMPILED)
  lua_pushboolean(L, true);
#else
  lua_pushboolean(L, false);
#endif
  return 1;
}

static const luaL_Reg funcs_envconf[] = {
  /* global_State */
  {"coloredoutput", coloredoutput},
  {"setcompatibilitymode", setcompatibilitymode},
  /* luaconf macros */
  {"shorterrors", shorterrors},
  {"utf8names", utf8names},
  {"tablemt", tablemt},
  {"paranoidcompat", paranoidcompat},
  {"mutloopkeys", mutloopkeys},
  {"canloadbytecode", canloadbytecode},
  {nullptr, nullptr}
};

PLUTO_NEWLIB(envconf);
