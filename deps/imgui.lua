local imgui_version = 'v1.93.0'

local imgui_dest_dir = mg.get_build_dir() .. 'deps/imgui/'
local imgui_url = 'https://github.com/ocornut/imgui/archive/refs/tags/' .. imgui_version ..'-docking.zip'
if net.download(imgui_url, imgui_dest_dir, '21F68BEFA1DB22BDA67D61DADA7D89F1') then
	io.write('imgui: Updated to ' .. imgui_version ..'\n')
	-- os.copy_file('config/imgui/imconfig.h', imgui_dest_dir .. 'imconfig.h')
else
	io.write('imgui: up-to-date\n')
	-- os.copy_file('config/imgui/imconfig.h', imgui_dest_dir .. 'imconfig.h')
end

if (mg.platform() == 'windows') then
	local imgui = mg.project({
		name = "imgui",
		type = mg.project_type.sources,
		sources = {
			imgui_dest_dir .. '*.cpp',
			imgui_dest_dir .. 'backends/imgui_impl_win32.cpp'},
		includes = merge(imgui_dest_dir, imgui_dest_dir .. 'backends/', mg.get_build_dir() .. 'deps/'),
		compile_options = {'-g'}
	})

	return {project = imgui, includes = {'deps/' .. imgui_dest_dir, 'deps/' .. imgui_dest_dir .. 'backends/'}}
elseif (mg.platform() == 'linux') then
	local imgui = mg.project({
		name = "imgui",
		type = mg.project_type.sources,
		sources = {
			imgui_dest_dir .. '*.cpp'},
		includes = merge(imgui_dest_dir, imgui_dest_dir .. 'backends/'),
		compile_options = {'-g'}
	})

	return {project = imgui, includes = {'deps/' .. imgui_dest_dir, 'deps/' .. imgui_dest_dir .. 'backends/'}}
end