file(GLOB lua_sources "${NOVA_LUA}/src/*.c")
list(REMOVE_ITEM lua_sources "${NOVA_LUA}/src/lua.c" "${NOVA_LUA}/src/luac.c")
add_library(nova-lua SHARED ${lua_sources})
target_compile_definitions(nova-lua PUBLIC LUA_BUILD_AS_DLL)
target_include_directories(nova-lua PUBLIC "${NOVA_LUA}/src")

# The game and the server export their symbols so a mod's native DLL can link to them. Windows
# allows a module 65,535 exports, and the list of every symbol passed that (LNK1189, patch 736):
# four fifths of it were std:: templates, lambdas and Concurrency:: templates instantiated in the
# game's objects, which a DLL never takes from the game (it instantiates its own). With Python at
# hand the list is made as before and those are left out; without it every symbol is exported.
find_program(NOVA_PYTHON NAMES python python3)
set(nova_export_filter "${CMAKE_CURRENT_BINARY_DIR}/nova-exports.py")
file(WRITE "${nova_export_filter}" [==[
import ctypes, sys
source, target = sys.argv[1], sys.argv[2]
undecorate = ctypes.WinDLL("dbghelp").UnDecorateSymbolName
undecorate.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint, ctypes.c_uint]
undecorate.restype = ctypes.c_uint
buffer = ctypes.create_string_buffer(16384)
kept, dropped, out = 0, 0, []
for line in open(source, encoding="latin-1"):
    parts = line.split()
    if line[:1] not in "\t " or not parts:
        out.append(line)
        continue
    # The name alone (UNDNAME_NAME_ONLY), so a std:: argument or return type decides nothing.
    name = buffer.value.decode("latin-1") if undecorate(parts[0].encode("latin-1"), buffer, 16384, 0x1000) else ""
    if name.startswith(("std::", "Concurrency::", "<lambda_")):
        dropped += 1
        continue
    kept += 1
    out.append(line)
if kept < 100:
    sys.exit("nova-exports: only %d symbols found in %s" % (kept, source))
if kept > 65000:
    sys.exit("nova-exports: %d symbols are still exported; a module holds 65,535" % kept)
with open(target, "w", encoding="latin-1", newline="\n") as f:
    f.writelines(out)
print("nova-exports: %d exported, %d std, Concurrency and lambda symbols left out" % (kept, dropped))
]==])

foreach(app Cube Server)
  target_sources(${app} PRIVATE "${NOVA_ENGINE}/Nova.cpp")
  target_include_directories(${app} PRIVATE "${NOVA_ENGINE}" "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(${app} PRIVATE nova-lua)
  set_target_properties(${app} PROPERTIES OUTPUT_NAME "Nova${app}")
  if(MSVC AND NOVA_PYTHON)
    set_target_properties(${app} PROPERTIES ENABLE_EXPORTS ON)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.objs"
         CONTENT "$<JOIN:$<FILTER:$<TARGET_OBJECTS:${app}>,INCLUDE,\.obj$>,\n>\n")
    # __create_def leaves a list that is newer than the object list as it is (an empty one left by
    # a failed run too), so the old list is removed first.
    add_custom_command(TARGET ${app} PRE_LINK
      COMMAND "${CMAKE_COMMAND}" -E rm -f "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.all.def"
      COMMAND "${CMAKE_COMMAND}" -E __create_def "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.all.def"
              "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.objs"
      COMMAND "${NOVA_PYTHON}" -B "${nova_export_filter}" "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.all.def"
              "${CMAKE_CURRENT_BINARY_DIR}/nova-exports-${app}.def"
      VERBATIM)
    target_link_options(${app} PRIVATE "/DEF:nova-exports-${app}.def")
  else()
    set_target_properties(${app} PROPERTIES ENABLE_EXPORTS ON WINDOWS_EXPORT_ALL_SYMBOLS ON)
  endif()
endforeach()
