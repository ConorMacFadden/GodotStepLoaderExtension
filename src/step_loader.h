#ifndef STEP_LOADER_H
#define STEP_LOADER_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/typed_array.hpp>

// Minimal OCCT forward declarations
class TopoDS_Shape;

using namespace godot;

class StepLoader : public RefCounted {
    GDCLASS(StepLoader, RefCounted)

protected:
    static void _bind_methods();

public:
    StepLoader();
    ~StepLoader();

    // Main loading functions
    Ref<ArrayMesh> load_step(String file_path, float quality = 1.0);
    TypedArray<ArrayMesh> load_step_lod(String file_path, TypedArray<float> qualities);
    
    // Material support
    TypedArray<Material> get_materials();
    void set_default_material(Ref<Material> material);

private:
    Ref<ArrayMesh> convert_shape_to_mesh(const TopoDS_Shape& shape, float quality);
    TypedArray<Material> extract_materials(void* doc_handle);  // Use void* to avoid includes
    
    Ref<Material> _default_material;
    TypedArray<Material> _extracted_materials;
};

#endif