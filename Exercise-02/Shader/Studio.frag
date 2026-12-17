// Studio shader for the showroom scene (task 5), based on Subin's version.
// Three point lights with diffuse and specular (Blinn-Phong) lighting and distance attenuation.
// Some parts (turntable groove and LED ring, wheels, windows, the car's shadow) are not
// separate meshes; they are coloured here based on the object-space position.

varying vec3 position; // eye space
varying vec3 normal;   // eye space
varying vec3 local;    // object space

uniform int material; // 0 room, 1 lamp, 2 turntable deck, 3 turntable rim, 4 car paint
uniform float time;   // seconds since start

const int NUM_LIGHTS = 3;
// must match the translation in OpenGLView::drawCar(): centres the car model
const vec3 CAR_OFFSET = vec3(0.883, 0.915, 0.527);

void main() {
    // Lamps glow on their own and are not lit. They flicker slightly over time.
    if (material == 1) {
        float flicker = 0.97 + 0.03 * sin(time);
        gl_FragColor = vec4(vec3(0.91, 0.95, 1.0) * flicker, 1.0);
        return;
    }

    vec3 N = normalize(normal);
    // The room is made of cubes. Their averaged vertex normals point diagonally at the
    // corners, so we use the real face normal instead (cross product of screen-space
    // derivatives of the position).
    if (material == 0) N = normalize(cross(dFdx(position), dFdy(position)));
    vec3 V = normalize(-position);
    if (dot(N, V) < 0.0) N = -N; // light back faces like front faces

    vec3 base = vec3(0.108, 0.125, 0.153); // room
    float gloss = 0.025;

    if (material == 2) { // turntable deck
        // fake contact shadow: darker inside an ellipse below the car
        float shadow = smoothstep(0.55, 1.05, length(local.xz / vec2(2.15, 4.0)));
        base = vec3(0.27, 0.29, 0.315) * mix(0.16, 1.0, shadow);
        // thin bright groove near the edge
        if (abs(length(local.xz) - 4.28) < 0.018) base = vec3(0.66);
    }
    if (material == 3) { // turntable rim
        base = vec3(0.24, 0.25, 0.28);
        gloss = 0.4;
        // orange LED ring around the rim, glows on its own
        if (abs(local.y + 0.28) < 0.022) {
            gl_FragColor = vec4(0.91, 0.64, 0.34, 1.0);
            return;
        }
    }
    if (material == 4) { // car
        base = vec3(0.69, 0.105, 0.055); // red paint
        gloss = 0.68;
        vec3 car = local + CAR_OFFSET; // car-centred coordinates, z is up
        // wheels: distance to the front or rear axle (both 2.445 from the centre at y = -0.205,
        // height 0.57), only on the outside of the body (|x| > 1.03)
        float wheel = length(vec2(abs(car.y + 0.205) - 2.445, car.z - 0.57));
        if (wheel < 0.58 && abs(car.x) > 1.03) {
            bool tyre = wheel > 0.405; // outer ring is the tyre, inside is the rim
            base = tyre ? vec3(0.034) : vec3(0.38, 0.40, 0.43);
            gloss = tyre ? 0.05 : 0.62;
        } else if (car.z > 1.31 && abs(car.x) < 1.17 && car.y > -0.95 && car.y < 2.1) {
            base = vec3(0.035, 0.07, 0.095); // dark windows on top of the body
        }
    }

    vec3 color = 0.29 * base; // ambient
    for (int i = 0; i < NUM_LIGHTS; i++) {
        vec3 toLight = gl_LightSource[i].position.xyz - position;
        vec3 L = normalize(toLight);
        vec3 H = normalize(L + V);
        float diffuse = max(dot(N, L), 0.0);
        float specular = pow(max(dot(N, H), 0.0), 64.0);
        float attenuation = 1.0 / (1.0 + 0.037 * dot(toLight, toLight));
        color += gl_LightSource[i].diffuse.rgb * (base * diffuse + gloss * specular) * attenuation;
    }

    if (material == 4) {
        // fake reflections on the paint: bright bands where the reflected view ray points
        // sideways or up (towards the light strips), plus a Fresnel-like rim at grazing angles
        vec3 R = reflect(-V, N);
        float bands = smoothstep(0.82, 0.99, abs(R.x)) + 0.7 * smoothstep(0.94, 0.99, R.y);
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);
        color += gloss * (0.65 * bands + 0.35 * fresnel);
    }
    gl_FragColor = vec4(color, 1.0);
}