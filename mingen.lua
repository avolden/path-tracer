require('mg/helpers')

if mg.need_generate() then
	mg.configurations({'debug', 'release'})
end

mincore = require('deps/mincore')
stb = require('deps/stb')

compile_options = {'-g', '-std=c++20', '-Wall', '-Wextra'}
link_options = {'-g'}
external_includes = {mincore.includes, mg.get_build_dir() .. 'deps/'}

if (mg.platform() == 'windows') then
	modular_win32 = require('deps/windows/modular_win32')

	compile_options = merge(compile_options, {
		'-D"PT_WINDOWS()=1"',
		'-D"PT_LINUX()=0"',
		'-D"PT_MAC()=0"',
		'-D"_CRT_SECURE_NO_WARNINGS"',
		-- '-D"_MT"',
		-- '-D"_DLL"',
		'-D_DISABLE_STRING_ANNOTATION',
		'-D_DISABLE_VECTOR_ANNOTATION',
		'-Wno-ignored-pragma-intrinsic' -- Warning raised on win32/misc.h pragma intrinsic
	})

	link_options = merge(link_options, {
		'-fuse-ld=lld-link',
		'-lShell32.lib',
		'-Xlinker /incremental:no',
		-- '-Xlinker /nodefaultlib:libcmt.lib',
		-- '-Xlinker /defaultlib:msvcrt.lib',
		'-Xlinker /manifest:embed',
		'-Xlinker /manifestinput:../src/app.manifest',
		-- '-lclang_rt.asan_dynamic_runtime_thunk-x86_64.lib',
		-- '-lclang_rt.asan_dynamic-x86_64.lib',
	})

	external_includes = merge(external_includes, {
		modular_win32.includes
	})
end

local pt = mg.project({
	name = 'path-tracer',
	type = mg.project_type.executable,
	sources = {'src/pt/**.cc'},
	includes = {'src/pt/'},
	external_includes = external_includes,
	compile_options = compile_options,
	link_options = link_options,
	dependencies = {mincore.project}
})

local ppm_png = mg.project{
	name = 'ppm-to-png',
	type = mg.project_type.executable,
	sources = {'src/ppm-to-png/**.cc'},
	includes = {'src/ppm-to-png/'},
	external_includes = external_includes,
	compile_options = compile_options,
	link_options = link_options,
	dependencies = {mincore.project}
}
if mg.need_generate() then
	mg.generate({pt, ppm_png})
end