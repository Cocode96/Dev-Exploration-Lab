#include "ufbx.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace std;

// Offline conversion: vertex cache keeps Kenney's authored skeletal motion.
// Runtime does not need an FBX parser or access to the source archives.
int main(int argc, char **argv)
{
    try
    {
        if (argc < 3)
            return 1;
        ufbx_load_opts options{};
        options.target_axes = ufbx_axes_left_handed_y_up;
        options.target_unit_meters = 1;
        options.evaluate_skinning = true;
        options.generate_missing_normals = true;
        ufbx_error error{};
        auto *scene = ufbx_load_file(argv[1], &options, &error);
        if (!scene)
            throw runtime_error(error.description.data);
        cout << "meshes " << scene->meshes.count << " animations " << scene->anim_stacks.count << '\n';
        for (auto *stack : scene->anim_stacks)
            cout << stack->name.data << ' ' << stack->time_begin << ' ' << stack->time_end << '\n';
        const bool animated = argc > 3;
        auto *animation_scene = animated ? ufbx_load_file(argv[3], &options, &error) : nullptr;
        if (animated && !animation_scene)
            throw runtime_error("Animation load failed");
        const ufbx_anim *source = scene->anim;
        if (animated)
        {
            source = animation_scene->anim;
            for (auto *stack : animation_scene->anim_stacks)
                if (stack->time_end - stack->time_begin > source->time_end - source->time_begin)
                    source = stack->anim;
        }
        const float duration = animated ? float(source->time_end - source->time_begin) : 0;
        const uint32_t frames = animated ? max(2u, uint32_t(ceil(duration * 30))) : 1;
        vector<float> vertices;
        uint32_t count = 0;
        for (uint32_t frame = 0; frame < frames; ++frame)
        {
            ufbx_evaluate_opts eval{};
            eval.evaluate_skinning = true;
            vector<ufbx_transform_override> overrides;
            if (animated)
                for (auto *node : scene->nodes)
                {
                    if (node->is_root)
                        continue;
                    if (auto *other = ufbx_find_node(animation_scene, node->name.data))
                        overrides.push_back(
                            {node->typed_id,
                             ufbx_evaluate_transform(source, other, source->time_begin + duration * frame / frames)});
                }
            ufbx_anim_opts anim_options{};
            anim_options.transform_overrides = {overrides.data(), overrides.size()};
            auto *clip = ufbx_create_anim(scene, &anim_options, &error);
            if (!clip)
                throw runtime_error("Animation binding failed");
            auto *pose = ufbx_evaluate_scene(scene, clip, 0, &eval, &error);
            if (!pose)
                throw runtime_error("Animation evaluation failed");
            size_t before = vertices.size();
            for (auto *node : pose->nodes)
            {
                auto *mesh = node->mesh;
                if (!mesh)
                    continue;
                vector<uint32_t> indices(mesh->max_face_triangles * 3);
                const auto normal_matrix = ufbx_matrix_for_normals(&node->geometry_to_world);
                for (auto face : mesh->faces)
                {
                    const auto triangles = ufbx_triangulate_face(indices.data(), indices.size(), mesh, face);
                    for (uint32_t i = 0; i < triangles * 3; ++i)
                    {
                        auto p = ufbx_get_vertex_vec3(&mesh->skinned_position, indices[i]);
                        auto n = ufbx_get_vertex_vec3(&mesh->skinned_normal, indices[i]);
                        if (mesh->skinned_is_local)
                        {
                            p = ufbx_transform_position(&node->geometry_to_world, p);
                            n = ufbx_transform_direction(&normal_matrix, n);
                        }
                        const auto uv =
                            mesh->vertex_uv.exists ? ufbx_get_vertex_vec2(&mesh->vertex_uv, indices[i]) : ufbx_vec2{};
                        const double length = sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
                        for (double value : {p.x, p.y, p.z, n.x / length, n.y / length, n.z / length, uv.x, 1 - uv.y})
                        {
                            if (!isfinite(value))
                                throw runtime_error("Non-finite vertex");
                            vertices.push_back(float(value));
                        }
                    }
                }
            }
            const uint32_t frame_count = uint32_t((vertices.size() - before) / 8);
            if (frame == 0)
                count = frame_count;
            if (!count || frame_count != count)
                throw runtime_error("Missing mesh or changing topology");
            ufbx_free_scene(pose);
            ufbx_free_anim(clip);
        }
        ofstream output(argv[2], ios::binary);
        const uint32_t header[] = {0x314d5644, count, frames};
        output.write(reinterpret_cast<const char *>(header), sizeof(header));
        output.write(reinterpret_cast<const char *>(&duration), sizeof(duration));
        output.write(reinterpret_cast<const char *>(vertices.data()), vertices.size() * sizeof(float));
        if (!output)
            throw runtime_error("Write failed");
        float low[3]{1e9f, 1e9f, 1e9f}, high[3]{-1e9f, -1e9f, -1e9f};
        for (size_t i = 0; i < vertices.size(); i += 8)
            for (int k = 0; k < 3; ++k)
            {
                low[k] = min(low[k], vertices[i + k]);
                high[k] = max(high[k], vertices[i + k]);
            }
        cout << count << " vertices, " << frames << " frames, " << duration << " seconds, bounds ";
        for (int k = 0; k < 3; ++k)
            cout << low[k] << ':' << high[k] << ' ';
        cout << '\n';
        ufbx_free_scene(scene);
        if (animation_scene)
            ufbx_free_scene(animation_scene);
    }
    catch (const exception &e)
    {
        cerr << e.what() << '\n';
        return 1;
    }
}
