#ifndef XDG_OMEGA_H_MESH_MANAGER_H
#define XDG_OMEGA_H_MESH_MANAGER_H

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "xdg/constants.h"
#include "xdg/element_face_accessor.h"
#include "xdg/mesh_manager_interface.h"

#include "Omega_h_library.hpp"
#include "Omega_h_mesh.hpp"

namespace xdg {

//! \brief How the volumes of an Omega_h mesh are identified
enum class ClassificationMode {
  UNSET,            //!< init() has not been called yet
  EXPLICIT_VOLUMES, //!< regions carry class_id tags or aka subdomain block in exodus
  SINGLE_VOLUME     //!< no classification; the whole mesh is one volume
};

//! \brief Mesh manager backed by the Omega_h simplex mesh library.
class OmegaHMeshManager : public MeshManager {
public:
  OmegaHMeshManager();

  ~OmegaHMeshManager() override = default;

  MeshLibrary mesh_library() const override { return MeshLibrary::OMEGA_H; }
  void load_file(const std::string &file_path) override;
  void init() override;

  //! \brief Assign material and boundary condition metadata from the
  //! Exodus element block and side set names
  //! this is much similar to the LibMesh implementation
  void parse_metadata() override;

  int num_volumes() const override { return volumes_.size(); }
  int num_surfaces() const override { return surfaces_.size(); }

  int num_ents_of_dimension(int dim) const override {
    switch (dim) {
    case 3:
      return num_volumes();
    case 2:
      return num_surfaces();
    default:
      return 0;
    }
  }

  int num_volume_elements(MeshID volume) const override {
    return get_volume_elements(volume).size();
  }

  int num_volume_elements() const override { return num_elements_; }

  int num_volume_faces(MeshID volume) const override;

  int num_surface_faces(MeshID surface) const override;

  int num_vertices() const override;

  std::vector<MeshID> get_volume_elements(MeshID volume) const override;

  std::vector<MeshID> get_surface_faces(MeshID surface) const override;

  std::vector<MeshID> element_connectivity(MeshID element) const override;

  std::vector<MeshID> face_connectivity(MeshID face) const override;

  MeshID get_boundary_face_element(MeshID face) const override;

  Vertex vertex_coordinates(MeshID vertex) const override;

  std::vector<Vertex> element_vertices(MeshID element) const override;

  std::vector<MeshID> face_vertices(MeshID face) const override;

  //! \brief Vertices of a local face of a tetrahedral element
  std::vector<Vertex> element_face_vertices(MeshID element, int local_face) const;

  SurfaceFaceType get_surface_face_type(MeshID surface_element_id) const override {
    // As Omega_h simplex meshes always use triangular surface elements
    return SurfaceFaceType::TRI;
  }

  SurfaceFaceType face_type(MeshID face) const override {
    return SurfaceFaceType::TRI;
  }

  VolumeElementType get_volume_element_type(MeshID volume) const override {
    // Omega_h simplex meshes always use tetrahedral volume elements
    return VolumeElementType::TET;
  }

  VolumeElementType element_type(MeshID element) const override {
    return VolumeElementType::TET;
  }

  MeshID adjacent_element(MeshID element, int face) const override;

  MeshID create_volume() override  { return next_volume_id(); };

  void add_surface_to_volume(MeshID volume, MeshID surface, Sense sense,
                             bool overwrite = false) override;

  std::pair<MeshID, MeshID> surface_senses(MeshID surface) const override;

  std::vector<MeshID> get_volume_surfaces(MeshID volume) const override;

  Sense surface_sense(MeshID surface, MeshID volume) const override;

  // Accessors
  Omega_h::Mesh *mesh() { return mesh_.get(); }
  const Omega_h::Mesh *mesh() const { return mesh_.get(); }

  ClassificationMode classification_mode() const { return classification_mode_; }

private:
  using InterfacePair = std::pair<MeshID, MeshID>;

  //! \brief Read an Exodus file that has no side sets. Omega_h's own reader
  //! aborts on these files, so the element blocks are read here instead.
  void read_exodus_without_side_sets(int exodus_file);

  //! \brief Whether the mesh carries volume and surface classification tags
  bool has_classification() const;

  //! \brief Assign every region to a volume and populate volumes_ and
  //! volume_elements_
  void discover_volumes();

  //! \brief Group faces by the pair of volumes on either side of them.
  //! Faces between two regions of the same volume are skipped and exterior
  //! faces are paired with ID_NONE.
  void discover_surface_elements();

  //! \brief Record which discovered interfaces the faces of each explicit
  //! side set belong to
  void map_sidesets_to_discovered_interfaces();

  //! \brief Create surfaces from side sets (split by interface when a side set
  //! spans more than one) and from interfaces not covered by any side set
  void create_surfaces_from_sidesets_and_interfaces();

  //! \brief Orient every surface face so its normal points out of the
  //! surface's forward volume
  void determine_surface_senses();

  //! \brief Map element and vertex ID spaces into contiguous index spaces
  void map_id_spaces();

  //! \brief Fetch Omega_h's derived adjacencies and coordinate array exactly
  //! once, single-threaded, and store them as members.
  void cache_derived_arrays();

  std::unique_ptr<Omega_h::Mesh> mesh_;

  ClassificationMode classification_mode_ {ClassificationMode::UNSET};

  //! Cached derived arrays/adjacencies
  Omega_h::Reals coords_;
  Omega_h::LOs elem_verts_;
  Omega_h::LOs face_verts_;
  Omega_h::Adj region_to_face_;
  Omega_h::Adj face_to_region_;

  //! Volume ID of each region (indexed by region)
  std::vector<MeshID> region_volumes_;

  //! Regions belonging to each volume
  std::unordered_map<MeshID, std::vector<MeshID>> volume_elements_;

  //! Faces on each discovered volume interface, keyed by the pair of volumes
  //! on either side (ID_NONE for the exterior of the mesh)
  std::map<InterfacePair, std::vector<MeshID>> interface_faces_;

  //! IDs of the explicit side sets in the mesh
  std::map<MeshID, std::string> sideset_names_;

  //! Faces of each side set, grouped by the interface they belong to
  std::map<MeshID, std::map<InterfacePair, std::vector<MeshID>>>
      sideset_interface_faces_;

  //! Surfaces created from each side set (more than one when a side set
  //! spans several interfaces)
  std::map<MeshID, std::vector<MeshID>> sideset_surfaces_;

  //! Faces belonging to each surface
  std::unordered_map<MeshID, std::vector<MeshID>> surface_faces_;

  //! Whether a face's stored vertex order must be reversed so that its
  //! normal points out of its surface's forward volume (indexed by face)
  std::vector<bool> face_flipped_;

  //! Mapping of surfaces to the volumes on either side. Volumes are ordered
  //! based on their sense with respect to the surface triangles
  std::map<MeshID, std::pair<MeshID, MeshID>> surface_senses_;

  int32_t num_elements_{-1};
};

//! \brief Face-vertex accessor for Omega_h tetrahedral elements
struct OmegaHElementFaceAccessor : public ElementFaceAccessor {
  OmegaHElementFaceAccessor(const OmegaHMeshManager *mesh_manager,
                            MeshID element)
      : ElementFaceAccessor(element), mesh_manager_(mesh_manager) {}

  std::vector<Vertex> face_vertices(int i) const override {
    return mesh_manager_->element_face_vertices(element_, i);
  }

  int num_faces() const override { return 4; }

  const OmegaHMeshManager *mesh_manager_;
};

} // namespace xdg

#endif // XDG_OMEGA_H_MESH_MANAGER_H