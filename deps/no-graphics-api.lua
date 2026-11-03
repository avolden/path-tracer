local function print_process(prefix, text)
	for line in string.gmatch(text or "", "[^\r\n]+") do
		io.write(prefix .. ': ' .. line .. '\n')
	end
end

local nga_dest_dir = mg.get_build_dir() .. 'deps/NoGraphicsApi/'
local nga_url = 'https://github.com/sebbbi/NoGraphicsAPI/archive/refs/heads/main.zip'
if net.download(nga_url, nga_dest_dir, 'B6F3E5EF480024974B8C6AFDBEB09F07') then
	subprocess = os.execute(nga_dest_dir, 'cmake -B build -G "Visual Studio 18 2026" -DNOGRAPHICSAPI_BUILD_EXAMPLES=true')
	print_process('NoGraphicsApi', subprocess.stdout)
	print_process('NoGraphicsApi error', subprocess.stderr)
	subprocess = os.execute(nga_dest_dir, 'cmake --build build --config Debug')
	print_process('NoGraphicsApi', subprocess.stdout)
	print_process('NoGraphicsApi error', subprocess.stderr)
else
	io.write('NoGraphicsAPI: up-to-date\n')
end

local vulkan_dir = os.getenv('VULKAN_SDK')

if not vulkan_dir then
	error('vulkan: Cannot find SDK')
else
	io.write('vulkan: Found SDK at \'', vulkan_dir, '\'\n')
end

if not string.find(vulkan_dir, '/', #vulkan_dir - 1) and not string.find(vulkan_dir, '\\', #vulkan_dir - 1) then
	vulkan_dir = vulkan_dir .. '/'
end

local nga = mg.project({
	name = 'NoGraphicApi',
	type = mg.project_type.prebuilt,
	static_libraries = {'NoGraphicsApi.lib', 'NoGraphicsAPIUtility_allocators.lib', 'NoGraphicsAPIUtility_textures.lib', 'NoGraphicsAPIUtility_uploads.lib', 'vulkan-1.lib'},
	static_library_directories = {nga_dest_dir .. 'build/Debug/', nga_dest_dir .. 'build/utility/Debug/', vulkan_dir .. 'lib/'}
})

return {
	project = nga,
	includes = {'deps/' .. nga_dest_dir .. 'include/', 'deps/' .. nga_dest_dir .. 'utility/include/'},
	shader_includes = {'deps/' .. nga_dest_dir .. 'include/', 'deps/' .. nga_dest_dir .. 'utility/include/'}
}