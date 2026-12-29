#include "export.h"

#include <stdio.h>
#include <stdarg.h>

#include "primitive.h"
#include "../system/arc.h"
#include "../system/log.h"
#include "../shaders/shadertoy_boilerplate.h"

//----------------------------------------------------------------------------------------------------------------------------
void shadertoy_start(struct string_buffer* b)
{
    const uint8_t* boiler_plate = shadertoy_boilerplate_shader;
    while (*boiler_plate != 0 && b->remaining > 0)
    {
        *(b->current++) = *(boiler_plate++);
        b->remaining++;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void shadertoy_export_primitive(struct string_buffer* b, struct primitive * const p, uint32_t index, float smooth_value)
{
    if (p->shape == shape_spline)
    {
        for(uint32_t arc_index=0; arc_index<p->num_arcs; ++arc_index)
        {
            bprintf(b, "\tfloat d%d_%d = ", index, arc_index);
            bprintf(b, "sd_oriented_ring(p, vec2(%f, %f), vec2(%f, %f), vec2(%f, %f), %f, %f);\n",
                    p->arcs[arc_index].center.x, p->arcs[arc_index].center.y,
                    p->arcs[arc_index].direction.x, p->arcs[arc_index].direction.y, sinf(p->arcs[arc_index].aperture), cosf(p->arcs[arc_index].aperture),
                    p->arcs[arc_index].radius, p->thickness);
            bprintf(b, "\tblend = smooth_minimum(max(d, 0.0), d%d_%d, pixel_size);\n", index, arc_index);
            bprintf(b, "\td = blend.x;\n");
            bprintf(b, "\tcolor = mix(color, vec3(%f, %f, %f), blend.y);\n", p->color.red, p->color.green, p->color.blue);
        }
        return;
    }

    bprintf(b, "\tfloat d%d = ", index);

    switch(p->shape)
    {
        case shape_disc : bprintf(b, "sd_disc(p, vec2(%f, %f), %f);\n", p->points[0].x, p->points[0].y, p->roundness);break;

        case shape_oriented_box : bprintf(b, "sd_oriented_box(p, vec2(%f, %f), vec2(%f, %f), %f);\n", 
                                          p->points[0].x, p->points[0].y, p->points[1].x, p->points[1].y, p->width);break;

        case shape_triangle : bprintf(b, "sd_triangle(p, vec2(%f, %f), vec2(%f, %f), vec2(%f, %f));\n",
                                      p->points[0].x, p->points[0].y, p->points[1].x, p->points[1].y, p->points[2].x, p->points[2].y);break;

        case shape_oriented_ellipse : bprintf(b, "sd_oriented_ellipse(p, vec2(%f, %f), vec2(%f, %f), %f);\n",
                                             p->points[0].x, p->points[0].y, p->points[1].x, p->points[1].y, p->width);
                                      break;

        case shape_pie : 
        {
            bprintf(b, "sd_oriented_pie(p, vec2(%f, %f), vec2(%f, %f), vec2(%f, %f), %f);\n", 
                    p->points[0].x, p->points[0].y, p->direction.x, p->direction.y,
                    sinf(p->aperture), cosf(p->aperture), p->radius);
            break;
        }

        case shape_arc :
        {
            bprintf(b, "sd_oriented_ring(p, vec2(%f, %f), vec2(%f, %f), vec2(%f, %f), %f, %f);\n",
                    p->center.x, p->center.y, p->direction.x, p->direction.y,
                    sinf(p->aperture), cosf(p->aperture), p->radius, p->thickness);
            break;
        }

        default: log_error("shape type %d cannot be exported", p->shape); break;
    }

    if (p->fill_mode == fill_hollow)
        bprintf(b, "\td%d = abs(d);\n", index);

    if (p->shape == shape_oriented_box || p->shape == shape_triangle)
        bprintf(b, "\td%d -= %f;\n", index, p->roundness);

    bprintf(b, "\tblend = smooth_minimum(d%d, d, %f);\n", index, smooth_value);
    bprintf(b, "\td = blend.x;\n");
    bprintf(b, "\tcolor = mix(vec3(%f, %f, %f), color, blend.y);\n", p->color.red, p->color.green, p->color.blue);
}

//----------------------------------------------------------------------------------------------------------------------------
void shadertoy_finalize(struct string_buffer* b)
{
    bprintf(b, "\n\treturn vec4(color, d);\n}\n\n");
    bprintf(b, "//--------------\n// Pixel shader\n//--------------\n");
    bprintf(b, "void mainImage( out vec4 fragColor, in vec2 fragCoord)\n");
    bprintf(b, "{\n\tvec2 p = fragCoord/iResolution.y;\n");
    bprintf(b, "\tp.y = 1.0 - p.y;\n");
    bprintf(b, "\tp.x -= (iResolution.y / iResolution.x) * 0.5;\n");
    bprintf(b, "\tvec4 color_distance = map(p);\n");
    bprintf(b, "\tvec3 col = mix(vec3(1.0), vec3(color_distance.rgb), 1.0-smoothstep(0.0,length(dFdx(p) + dFdy(p)), color_distance.a));\n");
    bprintf(b, "\tfragColor = vec4(pow(col, vec3(1.0/ 2.2)),1.0);\n}\n");
}
