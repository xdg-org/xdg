#ifndef XDG_DEVICE_RAY_H
#define XDG_DEVICE_RAY_H

#ifndef __SLANG__
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#endif


namespace xdg {

// Slang does not support STL types so we typedef depending on whether compiling for C++ or Slang
#ifdef __SLANG__
typedef int int32;
#else
using int32 = std::int32_t;
#endif

//! C++/Slang compilable struct representing a ray and its associated hit information.
struct XDGRayHit {
  double origin[3];
  double direction[3];
  double t_min;
  double t_max;
  int32 volume;
  int32 last_hit_primitive = -1;

  double distance;
  int32 surface;
  int32 primitive;
  int32 point_in_volume;
  int32 next_volume;
  double normal[3];
};

#ifndef __SLANG__

// Static assertions to ensure that the sizes of the structures are as expected
// between host and device code. This is important for ensuring that the data layout
// is consistent across different platforms and compilers, especially when using
// GPU acceleration or other device-specific features.
static_assert(sizeof(int32) == 4);
static_assert(offsetof(XDGRayHit, origin) == 0);
static_assert(offsetof(XDGRayHit, volume) == 64);
static_assert(offsetof(XDGRayHit, distance) == 72);
static_assert(offsetof(XDGRayHit, normal) == 96);
static_assert(sizeof(XDGRayHit) == 120);

class RayTracer; // forward declaration of RayTracer class

//! Host and device storage for a batch of ray-hit records allocated by XDG::allocate_rayhit_buffer().
//! The allocating ray tracer handles transfers and releases device memory.
class XDGRayHitBuffer {
  public:
    std::vector<XDGRayHit> host_storage {};
    XDGRayHit* device_storage {nullptr};
    std::size_t count {0};
    int device_id {-1};

    //! Allocate a ray-hit buffer owned by the given ray tracer.
    static XDGRayHitBuffer allocate(std::shared_ptr<RayTracer> ray_tracer,
                                    std::size_t count);

    //! Return the ray tracer that allocated and owns this buffer.
    const std::shared_ptr<RayTracer>& owning_ray_tracer() const { return owning_ray_tracer_; }

    //! Copy count records from host_storage to device_storage before tracing.
    void upload() const;

    //! Copy count records from device_storage into host_storage to read the results.
    void download();

    //! Free the device allocation and clear the buffer, including its host records.
    void release();

  private:
    std::shared_ptr<RayTracer> owning_ray_tracer_ {nullptr};
};

#endif // ifndef __SLANG__

} // namespace xdg

#endif // XDG_DEVICE_RAY_H
