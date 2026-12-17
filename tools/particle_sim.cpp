#include <iostream>
#include <memory>
#include <string>

#include "xdg/error.h"
#include "xdg/mesh_manager_interface.h"
#include "xdg/vec3da.h"
#include "xdg/xdg.h"

#include "argparse/argparse.hpp"

#include "particle_sim.h"

using namespace xdg;

int main(int argc, char** argv) {

// argument parsing
argparse::ArgumentParser args("XDG Particle Pseudo-Simulation", "1.0", argparse::default_arguments::help);

args.add_argument("filename")
    .help("Path to the input file");

args.add_argument("-v", "--verbose")
    .default_value(false)
    .implicit_value(true)
    .help("Enable verbose output of particle events");

args.add_argument("-m", "--mfp")
    .default_value(1.0)
    .help("Mean free path of the particles").scan<'g', double>();

args.add_argument("-n", "--n-particles")
    .default_value(100u)
    .help("Number of particles to simulate").scan<'u', uint32_t>();

args.add_argument("-e", "--max-events")
    .default_value(1000u)
    .help("Maximum number of events per particle").scan<'u', uint32_t>();

args.add_argument("-g", "--ipc-graveyard")
    .default_value(false)
    .implicit_value(true)
    .help("Treat the implicit complement as a graveyard (i.e. particles that enter it are killed)");

args.add_argument("-m", "--mesh-library")
    .help("Mesh library to use. One of (MOAB, LIBMESH, OPENFOAM)")
    .default_value("MOAB");

args.add_argument("-r", "--rt-library")
    .help("Ray tracing library to use. One of (EMBREE, GPRT, CUBQL)")
    .default_value("EMBREE");
try {
  args.parse_args(argc, argv);
}
catch (const std::runtime_error& err) {
  std::cout << err.what() << std::endl;
  std::cout << args;
  exit(0);
}

// Problem Setup
srand48(42);

SimulationData sim_data;

// create a mesh manager
std::string mesh_str = args.get<std::string>("--mesh-library");
std::string rt_str = args.get<std::string>("--rt-library");

RTLibrary rt_lib;
if (rt_str == "EMBREE")
  rt_lib = RTLibrary::EMBREE;
else if (rt_str == "GPRT")
  rt_lib = RTLibrary::GPRT;
else if (rt_str == "CUBQL")
  rt_lib = RTLibrary::CUBQL;
else
  fatal_error("Invalid ray tracing library '{}' specified", rt_str);

MeshLibrary mesh_lib;
if (mesh_str == "MOAB")
  mesh_lib = MeshLibrary::MOAB;
else if (mesh_str == "LIBMESH") {
  mesh_lib = MeshLibrary::LIBMESH;
  if (rt_lib == RTLibrary::GPRT)
    fatal_error("LibMesh is not currently supported with GPRT");
}
else if (mesh_str == "OPENFOAM") {
  mesh_lib = MeshLibrary::OPENFOAM;
  if (rt_lib == RTLibrary::GPRT)
    fatal_error("OpenFOAM is not currently supported with GPRT");
}
else
  fatal_error("Invalid mesh library '{}' specified", mesh_str);

// create an XDG instance with the specified mesh and ray tracing library
std::shared_ptr<XDG> xdg = XDG::create(mesh_lib, rt_lib);
const auto& mm = xdg->mesh_manager();
mm->load_file(args.get<std::string>("filename"));
mm->init();
mm->parse_metadata();
xdg->prepare_raytracer();

sim_data.xdg_ = xdg;

// update the mean free path
sim_data.mfp_ = args.get<double>("--mfp");

sim_data.verbose_particles_ = args.get<bool>("--verbose");
sim_data.implicit_complement_is_graveyard_ = args.get<bool>("--ipc-graveyard");
sim_data.n_particles_ = args.get<uint32_t>("--n-particles");
sim_data.max_events_ = args.get<uint32_t>("--max-events");

transport_particles(sim_data);

// report distances in each cell in a table
write_message("Cell Track Lengths");
write_message("-----------");
for (const auto& [cell, dist] : sim_data.cell_tracks) {
  write_message("Cell {}: {}", cell, dist);
}
write_message("-----------");


return 0;
}
