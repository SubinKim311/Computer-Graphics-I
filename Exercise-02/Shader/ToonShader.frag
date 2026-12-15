#version 120

// Variables received from the vertex shader
varying vec3 vNormal;
varying vec3 vPosition;
varying vec4 vColor;

void main()
{
    // Normalize the surface normal
    vec3 normal = normalize(vNormal);

    // Calculate the direction towards the light source
    vec3 lightDir = normalize(
        gl_LightSource[0].position.xyz - vPosition
    );

    // Calculate diffuse lighting intensity
    float intensity = max(dot(normal, lightDir), 0.0);

    // Quantize lighting into four brightness levels
    float brightness;

    if (intensity > 0.95)
        brightness = 1.0;
    else if (intensity > 0.70)
        brightness = 0.80;
    else if (intensity > 0.40)
        brightness = 0.55;
    else
        brightness = 0.25;

    // Apply toon shading to the original color
    vec3 toonColor = vColor.rgb * brightness;

    // Output the final fragment color
    gl_FragColor = vec4(toonColor, vColor.a);
}