#version 330 core

in vec3 worldNormal;
in vec3 worldPosition;

out vec4 FragColor;

uniform vec3 objectColor;

void main()
{
    vec3 normal = normalize(worldNormal);
    vec3 lightDirection = normalize(vec3(-0.45, 0.82, 0.36));
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float ambient = 0.34;
    vec3 litColor = objectColor * (ambient + 0.76 * diffuse);

    float distanceFromCamera = length(worldPosition);
    float fog = clamp((distanceFromCamera - 42.0) / 75.0, 0.0, 0.38);
    vec3 skyColor = vec3(0.42, 0.63, 0.76);
    FragColor = vec4(mix(litColor, skyColor, fog), 1.0);
}
