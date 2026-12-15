#pragma once

#include "core/lock.hh"
#include "hittable.hh"
#include "math/vec4.hh"

#include <stdint.h>

#include <atomic.hh>
#include <string_view.hh>
#include <vector.hh>

#include "core/thread.hh"
#include "core/time.hh"

namespace pt
{
	struct hittable;
	struct bvh_tree;

	struct camera
	{
		struct desc
		{
			uint32_t width {640};
			uint32_t height {480};
			vec4     look_at {0, 0, 0, 0};
			vec4     center {13, 2, 3, 0};
			vec4     up {0, 1, 0, 1};
			float    fov {20.f};
			float    defocus_angle {0.6};
			float    focus_dist {10};
			uint32_t samples {100};
		};

		camera() = default;
		~camera();

		void init(desc const& d);
		void render(bvh_tree const& bvh, mc::array_view<hittable*> world);
		void stop_render();
		void save_to_file(mc::string_view filename);

		ray  get_ray(uint32_t x, uint32_t y);
		vec4 defocus_disk_sample();
		vec4 ray_color(ray r, bvh_tree const& bvh, mc::array_view<hittable*> world,
		               uint32_t d);

		desc d;
		bool preview = false;

		float img_ratio;
		float vp_h;
		float vp_w;
		vec4  u, v, w;

		float sample_scale;

		vec4 vp_u;
		vec4 vp_v;
		vec4 pixel_du;
		vec4 pixel_dv;
		vec4 defocus_du;
		vec4 defocus_dv;
		vec4 vp_ul;
		vec4 pixel_00;

		uint32_t max_depth;

		time::stamp             render_start {0};
		mc::atomic<time::stamp> render_end {0};

		struct render_job
		{
			uint32_t start_x;
			uint32_t start_y;
		};

		uint32_t stride {0};

		static constexpr uint32_t max_pixels_by_job = 5000;

		struct mt_process
		{
			uint8_t* buf;
			thread   thread;
		};

		mc::vector<mt_process> processes;
		mc::vector<render_job> jobs;
		mc::atomic<uint32_t>   jobs_id {0};

		uint8_t*             buf {nullptr};
		uint32_t             off {0};
		mutex                l;
		mc::atomic<uint32_t> pixel_count {0};
		mc::atomic<float>    total_time {0.f};

		mc::atomic<bool> stop {false};
	};
}