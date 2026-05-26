#version 330 core

layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec3 FragNormal;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform sampler2D diffuseTex;

void main() {
    vec3 color = vec3(0.8, 0.5, 1.0);
    color = vec3(1.0);

    vec3 ambient = 0.5 * color;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);

    vec3 diffuse = diff * color;

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = max(dot(viewDir, reflectDir), 0.0);

    vec3 specular = vec3(0.0) * spec;
    vec4 texCol = texture(diffuseTex, TexCoord);

    if (texCol.a < 0.9) discard;

    vec3 result = (ambient + diffuse + specular) * texCol.rgb;

    FragColor = vec4(result, 1.0);
    FragNormal = norm * 0.5 + 0.5;
}