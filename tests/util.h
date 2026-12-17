#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "xdg/constants.h"
#include "xdg/ray_tracers.h"
#include "xdg/mesh_managers.h"
#include "xdg/available_device_probe.h"
#include "xdg/xdg.h"

#include "xdg/fmt_formatters.h"

#include <fmt/format.h>

namespace xdg::test {

struct XDGBackendFixture {
  MeshLibrary mesh_library;
  RTLibrary rt_library;
  std::shared_ptr<XDG> xdg;

  std::string label() const {
    return MESH_LIB_TO_STR.at(mesh_library) + "/" +
           RT_LIB_TO_STR.at(rt_library);
  }
};

inline XDGBackendFixture make_xdg_backend_fixture(
  MeshLibrary mesh_library,
  RTLibrary rt_library,
  const std::string& filename)
{
  auto xdg = XDG::create(mesh_library, rt_library);
  xdg->mesh_manager()->load_file(filename);
  xdg->mesh_manager()->init();
  xdg->mesh_manager()->parse_metadata();
  xdg->prepare_raytracer();

  return {mesh_library, rt_library, xdg};
}

using MOAB_Interface = std::integral_constant<MeshLibrary, MeshLibrary::MOAB>;
using LibMesh_Interface = std::integral_constant<MeshLibrary, MeshLibrary::LIBMESH>;
using OpenFOAM_Interface = std::integral_constant<MeshLibrary, MeshLibrary::OPENFOAM>;

using Embree_Raytracer = std::integral_constant<RTLibrary, RTLibrary::EMBREE>;
using GPRT_Raytracer = std::integral_constant<RTLibrary, RTLibrary::GPRT>;
using CuBQL_Raytracer = std::integral_constant<RTLibrary, RTLibrary::CUBQL>;
} // namespace xdg::test

namespace Catch {

template<typename MeshTag, typename RayTag>
struct StringMaker<std::pair<MeshTag, RayTag>> {
  static std::string convert(std::pair<MeshTag, RayTag>) {
    return fmt::format("{}/{}", xdg::MESH_LIB_TO_STR.at(MeshTag::value),
                       xdg::RT_LIB_TO_STR.at(RayTag::value));
  }
};

} // namespace Catch

// Library availability checks

inline bool ray_tracer_available(xdg::RTLibrary rt) {
  switch (rt) {
    case xdg::RTLibrary::EMBREE:
    #ifdef XDG_ENABLE_EMBREE
      return true;
    #else
      return false;
    #endif

    case xdg::RTLibrary::GPRT:
    #ifdef XDG_ENABLE_GPRT
      return system_has_vk_device();
    #else
      return false;
    #endif

    case xdg::RTLibrary::CUBQL:
    #ifdef XDG_ENABLE_CUBQL
      return system_has_omp_target_device();
    #else
      return false;
    #endif
  }

  return false;
}

inline bool mesh_library_available(xdg::MeshLibrary mesh) {
  switch (mesh) {
    case xdg::MeshLibrary::MOCK:
      return true;

    case xdg::MeshLibrary::MOAB:
    #ifdef XDG_ENABLE_MOAB
      return true;
    #else
      return false;
    #endif

    case xdg::MeshLibrary::LIBMESH:
    #ifdef XDG_ENABLE_LIBMESH
      return true;
    #else
      return false;
    #endif

    case xdg::MeshLibrary::OPENFOAM:
    #ifdef XDG_ENABLE_OPENFOAM
      return true;
    #else
      return false;
    #endif
  }

  return false;
}

inline void check_ray_tracer_supported(xdg::RTLibrary rt) {
  if (!ray_tracer_available(rt)) {
    SKIP(fmt::format("{} backend unavailable; skipping.", xdg::RT_LIB_TO_STR.at(rt)));
  }
}

inline void check_mesh_library_supported(xdg::MeshLibrary mesh) {
  if (!mesh_library_available(mesh)) {
    SKIP(fmt::format("{} backend unavailable; skipping.", xdg::MESH_LIB_TO_STR.at(mesh)));
  }
}

//! The path of an OpenFOAM polyMesh fixture, skipping the test if it is absent
//!
//! The polyMesh fixtures are directories in the separate test files repository,
//! so a checkout predating them skips the OpenFOAM case rather than failing,
//! which would say nothing about the backend.
inline std::string openfoam_fixture(const std::string& dir) {
  if (!std::filesystem::exists(std::filesystem::path(dir) / "points")) {
    SKIP("polyMesh fixture '" + dir +
         "' is not present in this checkout of the test files; skipping.");
  }
  return dir;
}

// Factories

inline std::unique_ptr<xdg::MeshManager>
create_mesh_manager(xdg::MeshLibrary mesh) {
  #ifdef XDG_ENABLE_MOAB
  if (mesh == xdg::MeshLibrary::MOAB)
    return std::make_unique<xdg::MOABMeshManager>();
  #endif

  #ifdef XDG_ENABLE_LIBMESH
  if (mesh == xdg::MeshLibrary::LIBMESH)
    return std::make_unique<xdg::LibMeshManager>();
  #endif

  #ifdef XDG_ENABLE_OPENFOAM
  if (mesh == xdg::MeshLibrary::OPENFOAM)
    return std::make_unique<xdg::OpenFOAMMeshManager>();
  #endif

  return nullptr;
}

inline std::shared_ptr<xdg::RayTracer>
create_raytracer(xdg::RTLibrary rt) {
  #ifdef XDG_ENABLE_EMBREE
  if (rt == xdg::RTLibrary::EMBREE)
    return std::make_shared<xdg::EmbreeRayTracer>();
  #endif

  #ifdef XDG_ENABLE_GPRT
  if (rt == xdg::RTLibrary::GPRT)
    return std::make_shared<xdg::GPRTRayTracer>();
  #endif

  #ifdef XDG_ENABLE_CUBQL
  if (rt == xdg::RTLibrary::CUBQL)
    return std::make_shared<xdg::CuBQLRayTracer>();
  #endif

  return nullptr;
}
