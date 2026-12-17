varying vec3 position;
varying vec3 normal;

void main() {
  vec4 light = gl_LightSource[0].position;
  vec3 lightDir = normalize(light.xyz - position * light.w);
  float intensity = dot(lightDir, normalize(normal));

  vec4 color = vec4(0.1, 0.2, 0.2, 1.0); // Deep Shadow
  if (intensity >= 0.95) color = vec4(0.9, 1.0, 0.9, 1.0); // Highlight
  else if (intensity >= 0.5) color = vec4(0.5, 0.7, 0.3, 1.0); // Base Tone
  else if (intensity >= 0.25) color = vec4(0.2, 0.5, 0.2, 1.0); // Mid Shadow

	gl_FragColor = color;
}