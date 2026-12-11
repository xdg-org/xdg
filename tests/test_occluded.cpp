
// for testing
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_template_test_macros.hpp>

// xdg includes
#include "xdg/mesh_manager_interface.h"
#include "xdg/xdg.h"
#include "mesh_mocks.h"
#include "xdg/ray_tracers.h"
#include "util.h"

using namespace xdg;
using namespace xdg::test;

TEMPLATE_TEST_CASE("Occluded on MockedTriTetMesh", "[occluded][mock]",
                   Embree_Raytracer, 
                   CuBQL_Raytracer)
{
  constexpr auto rt_backend = TestType::value;
  check_ray_tracer_supported(rt_backend); // skip if backend not enabled at configuration time

  DYNAMIC_SECTION(fmt::format("Backend = {}", rt_backend))
  {
    auto rti = create_raytracer(rt_backend);
    REQUIRE(rti);

    auto mm = std::make_shared<MockedTriTetMesh>(false);
    mm->init();
    auto [volume_tree, element_tree] = rti->register_volume(mm, mm->volumes()[0]);

    rti->init();

    // setup ray to fire that won't hit the mock model
    Position r {-100.0, 0.0, 0.0};
    Direction u {1.0, 0.0, 0.0};
    double dist {0.0};

    bool result = rti->occluded(volume_tree, r, u, dist);
    REQUIRE(result == true);

    u = {-1.0, 0.0, 0.0};
    result = rti->occluded(volume_tree, r, u, dist);
    REQUIRE(result == false);
  }
}