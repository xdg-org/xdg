#include "xdg/device_ray.h"
#include "xdg/error.h"
#include "xdg/ray_tracing_interface.h"

#include <utility>


namespace xdg {

  XDGRayHitBuffer XDGRayHitBuffer::allocate(std::shared_ptr<RayTracer> ray_tracer,
                                            std::size_t count)
  {
    if (!ray_tracer) {
      fatal_error("Cannot allocate XDGRayHitBuffer without a valid ray tracer");
    }

    auto buffer = ray_tracer->allocate_rayhit_buffer(count);
    buffer.owning_ray_tracer_ = std::move(ray_tracer);
    return buffer;
  }

  void XDGRayHitBuffer::upload() const
  {
    owning_ray_tracer_->upload_ray_hits(*this);
  }

  void XDGRayHitBuffer::download()
  {
    owning_ray_tracer_->download_ray_hits(*this);
  }

  void XDGRayHitBuffer::release()
  {
    // The backend clears this buffer, including its reference to the tracer.
    auto tracer = owning_ray_tracer_;
    if (tracer) tracer->free_ray_hits(*this);
  }

}
