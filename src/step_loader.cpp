#include "step_loader.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

// OCCT includes - Complete headers needed for implementation
#include <STEPCAFControl_Reader.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <TDocStd_Document.hxx>          // ← Full document header
#include <TopExp_Explorer.hxx>
#include <BRep_Tool.hxx>
#include <BRepMesh_IncrementalMesh.hxx>  // ← Missing mesh builder header
#include <Poly_Triangulation.hxx>
#include <TopoDS.hxx>                    
#include <TopoDS_Face.hxx>               
#include <gp_Pnt.hxx>                    
#include <Poly_Triangle.hxx>             
#include <TDF_LabelSequence.hxx>         // ← Missing for TDF_LabelSequence
#include <IFSelect_ReturnStatus.hxx>     // ← Missing for IFSelect_ReturnStatus

using namespace godot;

void StepLoader::_bind_methods() {
    // Bind main methods
    ClassDB::bind_method(D_METHOD("load_step", "file_path", "quality"), &StepLoader::load_step, DEFVAL(1.0));
    ClassDB::bind_method(D_METHOD("load_step_lod", "file_path", "qualities"), &StepLoader::load_step_lod);
    
    // Material methods
    ClassDB::bind_method(D_METHOD("get_materials"), &StepLoader::get_materials);
    ClassDB::bind_method(D_METHOD("set_default_material", "material"), &StepLoader::set_default_material);
}

StepLoader::StepLoader() {
    _default_material.instantiate();
}

StepLoader::~StepLoader() {
}

Ref<ArrayMesh> StepLoader::load_step(String file_path, float quality) {
    // Check file exists
    Ref<FileAccess> file = FileAccess::open(file_path, FileAccess::READ);
    if (file.is_null()) {
        UtilityFunctions::print("Error: Cannot open STEP file: ", file_path);
        return Ref<ArrayMesh>();
    }
    file->close();

    // Initialize OCCT reader
    STEPCAFControl_Reader reader;
    
    // Read the STEP file
    String utf8_path = file_path.utf8().get_data();
    IFSelect_ReturnStatus status = reader.ReadFile(utf8_path.utf8().get_data());
    
    if (status != IFSelect_RetDone) {
        UtilityFunctions::print("Error: Failed to read STEP file");
        return Ref<ArrayMesh>();
    }

    // Transfer to document
    Handle(TDocStd_Document) doc;
    reader.Transfer(doc);

    // Get shape tool
    Handle(XCAFDoc_ShapeTool) shape_tool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());
    TDF_LabelSequence labels;
    shape_tool->GetFreeShapes(labels);

    if (labels.Length() == 0) {
        UtilityFunctions::print("Error: No shapes found in STEP file");
        return Ref<ArrayMesh>();
    }

    // Get the first shape and convert to mesh
    TopoDS_Shape shape = shape_tool->GetShape(labels.Value(1));
    
    // Extract materials
    _extracted_materials = extract_materials(&doc);
    
    return convert_shape_to_mesh(shape, quality);
}

TypedArray<ArrayMesh> StepLoader::load_step_lod(String file_path, TypedArray<float> qualities) {
    TypedArray<ArrayMesh> lod_meshes;
    
    for (int i = 0; i < qualities.size(); i++) {
        float quality = qualities[i];
        Ref<ArrayMesh> mesh = load_step(file_path, quality);
        if (mesh.is_valid()) {
            lod_meshes.append(mesh);
        }
    }
    
    return lod_meshes;
}

Ref<ArrayMesh> StepLoader::convert_shape_to_mesh(const TopoDS_Shape& shape, float quality) {
    // Create mesh tessellation
    BRepMesh_IncrementalMesh mesh_builder(shape, 0.1 / quality, Standard_False, 0.5, Standard_True);
    
    if (!mesh_builder.IsDone()) {
        UtilityFunctions::print("Error: Mesh tessellation failed");
        return Ref<ArrayMesh>();
    }

    // Create Godot mesh
    Ref<ArrayMesh> array_mesh;
    array_mesh.instantiate();

    // Collect vertices, normals, and faces
    PackedVector3Array vertices;
    PackedVector3Array normals;
    PackedInt32Array indices;

    // Explore faces
    TopExp_Explorer face_explorer(shape, TopAbs_FACE);
    
    for (; face_explorer.More(); face_explorer.Next()) {
        const TopoDS_Face& face = TopoDS::Face(face_explorer.Current());  // ← Fixed: Now works with include
        TopLoc_Location location;
        
        Handle(Poly_Triangulation) triangulation = BRep_Tool::Triangulation(face, location);
        
        if (triangulation.IsNull()) continue;

        // Get transformation
        gp_Trsf transform = location.Transformation();
        
        // Extract vertices
        Standard_Integer vertex_offset = vertices.size();
        
        for (Standard_Integer i = 1; i <= triangulation->NbNodes(); i++) {
            gp_Pnt point = triangulation->Node(i);
            
            // Fixed: Use Transformed instead of Transforms
            gp_Pnt transformed_point = point.Transformed(transform);
            
            vertices.append(Vector3(transformed_point.X(), transformed_point.Y(), transformed_point.Z()));
        }

        // Extract triangles
        for (Standard_Integer i = 1; i <= triangulation->NbTriangles(); i++) {
            const Poly_Triangle& triangle = triangulation->Triangle(i);
            Standard_Integer n1, n2, n3;
            triangle.Get(n1, n2, n3);
            
            // Adjust for Godot's winding order and zero-based indexing
            indices.append(vertex_offset + n1 - 1);
            indices.append(vertex_offset + n3 - 1);
            indices.append(vertex_offset + n2 - 1);
        }
    }

    // Calculate normals (simplified - you may want more sophisticated normal calculation)
    normals.resize(vertices.size());
    for (int i = 0; i < indices.size(); i += 3) {
        Vector3 v0 = vertices[indices[i]];
        Vector3 v1 = vertices[indices[i + 1]];
        Vector3 v2 = vertices[indices[i + 2]];
        
        Vector3 normal = (v1 - v0).cross(v2 - v0).normalized();
        
        normals[indices[i]] = normal;
        normals[indices[i + 1]] = normal;
        normals[indices[i + 2]] = normal;
    }

    // Create mesh arrays
    Array mesh_arrays;
    mesh_arrays.resize(Mesh::ARRAY_MAX);
    mesh_arrays[Mesh::ARRAY_VERTEX] = vertices;
    mesh_arrays[Mesh::ARRAY_NORMAL] = normals;
    mesh_arrays[Mesh::ARRAY_INDEX] = indices;

    // Add surface to mesh
    array_mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, mesh_arrays);

    return array_mesh;
}

TypedArray<Material> StepLoader::extract_materials(void* doc_handle) {
    TypedArray<Material> materials;
    
    // Cast back to proper type
    Handle(TDocStd_Document)* doc_ptr = static_cast<Handle(TDocStd_Document)*>(doc_handle);
    Handle(TDocStd_Document) doc = *doc_ptr;
    
    // Get color tool
    Handle(XCAFDoc_ColorTool) color_tool = XCAFDoc_DocumentTool::ColorTool(doc->Main());
    
    // This is a simplified material extraction
    // You would need more sophisticated logic to properly extract
    // colors, textures, and material properties from the STEP file
    
    return materials;
}

TypedArray<Material> StepLoader::get_materials() {
    return _extracted_materials;
}

void StepLoader::set_default_material(Ref<Material> material) {
    _default_material = material;
}