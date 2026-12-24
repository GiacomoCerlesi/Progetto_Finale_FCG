#ifndef MODEL_HH
#define MODEL_HH

// Modello 3D letto da un file glTF 2.0 (dalla Tappa 06).
//
// Il file è letto da cgltf, una libreria esterna in un solo header (licenza MIT). Questo
// file fa la conversione dal formato glTF a quello del progetto:
// - ogni "primitive" del glTF (una mesh con un solo materiale) diventa una GPUMesh con i
//   vertici nel formato di sempre: posizione, normale, coordinate texture (8 float);
// - ogni materiale diventa un Material del modello di Phong, con la sua texture;
// - i nodi del glTF formano un grafo della scena: ogni nodo ha una matrice relativa al
//   padre, e la matrice di un pezzo nel mondo è il prodotto delle matrici lungo il ramo.
//
// Del glTF uso solo quello che serve al progetto: posizioni, normali, prime coordinate
// texture, la texture del colore di base e la ruvidità dei materiali. Normal map e
// animazioni sono ignorate.
//
// Dalla Tappa 10 si possono escludere dei nodi per nome (con tutti i loro figli): il modello
// della stazione contiene anche il terreno attorno all'edificio, che nella scena non serve.

// cgltf è un "single header": con CGLTF_IMPLEMENTATION l'header contiene anche il codice
// delle funzioni, non solo le dichiarazioni. Va definito in un solo file .cpp del programma:
// ogni tappa ne ha uno solo (main.cpp), che include questo header una volta.
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "glad/gl.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "lit.hh"
#include "mesh.hh"
#include "texture.hh"



class Model
{
public:
    // un nodo del grafo della scena: matrice relativa al padre (modificabile, per esempio
    // per far girare una ruota) e indice del padre nel vettore "nodes" (-1 per le radici)
    struct Node
    {
        std::string name;
        glm::mat4 local;
        int parent;
    };

    // I nodi sono in ordine "dall'alto verso il basso": ogni padre viene prima dei suoi
    // figli, così le matrici nel mondo si calcolano con un solo passaggio.
    std::vector<Node> nodes;

    // quota del punto più basso del modello (nel suo sistema di riferimento)
    float min_y = INFINITY;

private:
    struct Part
    {
        std::unique_ptr<GPUMesh> mesh;
        int node;     // nodo a cui è attaccata la mesh
        int material; // indice in "materials"
    };

    std::vector<Part> parts;
    std::vector<Material> materials;
    std::vector<bool> transparent;                // un valore per materiale
    std::vector<std::unique_ptr<Texture>> textures;
    std::vector<glm::mat4> rest_world; // matrici nel sistema del modello, solo in lettura

public:
    // "skip": nomi dei nodi da non caricare (dalla Tappa 10)
    explicit Model (const std::string& file, const std::vector<std::string>& skip = {})
    {
        cgltf_options options = {};
        cgltf_data* data = nullptr;
        if (cgltf_parse_file (&options, file.c_str (), &data) != cgltf_result_success
            || cgltf_load_buffers (&options, data, file.c_str ()) != cgltf_result_success) {
            std::cerr << "Failure: cannot load model " << file << std::endl;
            exit (1);
        }
        std::string folder = file.substr (0, file.find_last_of ('/') + 1);

        load_materials (data, folder);

        // grafo della scena: si parte dalle radici della scena principale
        const cgltf_scene* scene = data->scene ? data->scene : &data->scenes[0];
        for (cgltf_size i = 0; i < scene->nodes_count; ++i)
            load_node (data, scene->nodes[i], -1, skip);

        cgltf_free (data);
    }

    // Disegna il modello; "place" porta il suo sistema di riferimento nel mondo.
    // Tutti i materiali del glTF sono "double sided": le facce si vedono da entrambi i lati,
    // quindi qui l'eliminazione delle facce posteriori (GL_CULL_FACE) va spenta.
    // I vetri sono trasparenti: vanno disegnati per ultimi, quando dietro di loro c'è già
    // tutto il resto, mescolando il loro colore con quello già presente (blending).
    void draw (LitProgram& lit, const glm::mat4& place) const
    {
        std::vector<glm::mat4> world = world_matrices (place);

        glDisable (GL_CULL_FACE);
        for (const Part& p : parts)
            if (!transparent[p.material])
                lit.draw (*p.mesh, world[p.node], materials[p.material]);

        // La texture dei vetri è bianca con opacità circa 0,25 (65/255) in ogni punto, ma
        // lo shader del progetto non usa il canale alfa: l'opacità la do come costante del
        // blending. I vetri non scrivono nel depth buffer, così non nascondono quelli dietro.
        glEnable (GL_BLEND);
        glBlendColor (0.0f, 0.0f, 0.0f, 0.25f);
        glBlendFunc (GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
        glDepthMask (GL_FALSE);
        for (const Part& p : parts)
            if (transparent[p.material])
                lit.draw (*p.mesh, world[p.node], materials[p.material]);
        glDepthMask (GL_TRUE);
        glDisable (GL_BLEND);
        glEnable (GL_CULL_FACE);
    }

    // matrice del nodo nel sistema del modello, a riposo (prima di ogni animazione)
    const glm::mat4& rest (int node) const
    {
        return rest_world[node];
    }

    // indice del nodo con il nome dato, -1 se non c'è (dalla Tappa 10, per le porte)
    int find_node (const std::string& name) const
    {
        for (size_t i = 0; i < nodes.size (); ++i)
            if (nodes[i].name == name)
                return (int) i;
        return -1;
    }

private:
    // matrice nel mondo di ogni nodo: quella del padre per quella del nodo
    std::vector<glm::mat4> world_matrices (const glm::mat4& place) const
    {
        std::vector<glm::mat4> world (nodes.size ());
        for (size_t i = 0; i < nodes.size (); ++i)
            world[i] = (nodes[i].parent < 0 ? place : world[nodes[i].parent]) * nodes[i].local;
        return world;
    }

    // Materiali: il glTF descrive i materiali con il modello PBR (metallicità e ruvidità),
    // il progetto con quello di Phong. La conversione è approssimata:
    // - colore di base: la texture "baseColor", se c'è, altrimenti il colore costante;
    // - riflesso: più la superficie è liscia (ruvidità r bassa), più è intenso e stretto.
    //   Per l'esponente uso la corrispondenza classica tra il modello di Phong e la
    //   ruvidità delle microfaccette, n = 2 / r^4 - 2, limitata tra 4 e 256.
    void load_materials (const cgltf_data* data, const std::string& folder)
    {
        std::map<const cgltf_image*, const Texture*> loaded; // ogni immagine una volta sola
        for (cgltf_size i = 0; i < data->materials_count; ++i) {
            const cgltf_material& m = data->materials[i];
            const cgltf_pbr_metallic_roughness& pbr = m.pbr_metallic_roughness;
            Material mat;
            mat.color = glm::make_vec3 (pbr.base_color_factor);

            const cgltf_texture* t = pbr.base_color_texture.texture;
            if (t && t->image && t->image->uri) {
                if (!loaded.count (t->image)) {
                    textures.push_back (std::make_unique<Texture> (folder + t->image->uri));
                    loaded[t->image] = textures.back ().get ();
                }
                mat.texture = loaded[t->image];
            }

            float r = std::max (pbr.roughness_factor, 0.05f);
            mat.specular = glm::vec3 (0.5f * (1.0f - r));
            mat.shininess = glm::clamp (2.0f / std::pow (r, 4.0f) - 2.0f, 4.0f, 256.0f);

            materials.push_back (mat);
            transparent.push_back (m.alpha_mode == cgltf_alpha_mode_blend);
        }
    }

    // Un nodo e, ricorsivamente, i suoi figli: prima il padre, poi i figli (vedi "nodes").
    void load_node (const cgltf_data* data, const cgltf_node* n, int parent,
                    const std::vector<std::string>& skip)
    {
        Node node;
        node.name = n->name ? n->name : "";
        if (std::find (skip.begin (), skip.end (), node.name) != skip.end ())
            return;
        cgltf_node_transform_local (n, glm::value_ptr (node.local)); // per colonne, come glm
        node.parent = parent;
        nodes.push_back (node);
        int index = (int) nodes.size () - 1;
        rest_world.push_back (parent < 0 ? node.local : rest_world[parent] * node.local);

        if (n->mesh)
            for (cgltf_size i = 0; i < n->mesh->primitives_count; ++i)
                load_primitive (data, n->mesh->primitives[i], index);

        for (cgltf_size i = 0; i < n->children_count; ++i)
            load_node (data, n->children[i], index, skip);
    }

    // Una primitive del glTF: i suoi attributi sono in "accessor" separati (tutte le
    // posizioni, poi tutte le normali, ...); qui vengono riuniti vertice per vertice.
    void load_primitive (const cgltf_data* data, const cgltf_primitive& prim, int node)
    {
        if (prim.type != cgltf_primitive_type_triangles || !prim.indices || !prim.material)
            return;

        const cgltf_accessor* position = nullptr;
        const cgltf_accessor* normal = nullptr;
        const cgltf_accessor* uv = nullptr;
        for (cgltf_size i = 0; i < prim.attributes_count; ++i) {
            const cgltf_attribute& a = prim.attributes[i];
            if (a.type == cgltf_attribute_type_position) position = a.data;
            if (a.type == cgltf_attribute_type_normal) normal = a.data;
            if (a.type == cgltf_attribute_type_texcoord && a.index == 0) uv = a.data;
        }
        if (!position || !normal)
            return;

        std::vector<float> vertices;
        vertices.reserve (position->count * 8);
        for (cgltf_size v = 0; v < position->count; ++v) {
            float p[3], n[3], t[2] = {0.0f, 0.0f};
            cgltf_accessor_read_float (position, v, p, 3);
            cgltf_accessor_read_float (normal, v, n, 3);
            if (uv)
                cgltf_accessor_read_float (uv, v, t, 2);
            // punto più basso del modello: serve per appoggiare le ruote sulle rotaie
            min_y = std::min (min_y, (rest_world[node] * glm::vec4 (p[0], p[1], p[2], 1.0f)).y);
            // nel glTF v = 0 è il bordo superiore dell'immagine; Texture ribalta le
            // immagini perché v = 0 sia il bordo inferiore, come vuole OpenGL
            vertices.insert (vertices.end (), {p[0], p[1], p[2], n[0], n[1], n[2], t[0], 1.0f - t[1]});
        }

        std::vector<unsigned int> indices (prim.indices->count);
        for (cgltf_size i = 0; i < indices.size (); ++i)
            indices[i] = (unsigned int) cgltf_accessor_read_index (prim.indices, i);

        parts.push_back ({std::make_unique<GPUMesh> (vertices, indices), node,
                          (int) cgltf_material_index (data, prim.material)});
    }
};

#endif
