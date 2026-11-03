local mincore_dest_dir = mg.get_build_dir() .. 'deps/mincore/'
local mincore_url = 'https://github.com/avolden/mincore/archive/refs/heads/main.zip'
if net.download(mincore_url, mincore_dest_dir, 'd30f1493411b94bc98487a19d7bc61a5') then
	io.write('mincore: Updated \'main\' branch\n')
	os.copy_file('config/mincore/config.hh', mincore_dest_dir .. 'config.hh')
else
	io.write('mincore: up-to-date\n')
	os.copy_file('config/mincore/config.hh', mincore_dest_dir .. 'config.hh')
end

local mincore = require('build/deps/mincore/mingen')

return {project = mincore.project, includes = 'deps/' .. mincore_dest_dir .. 'src/'}