#version 410 core
out vec4 FragColor;

uniform vec4 rainColor;

void main()
{

    vec2 uv = gl_PointCoord;


    vec2 p = uv * 2.0 - 1.0;



    float x = abs(p.x);
    float y = abs(p.y);

    // Thin body + soft falloff
    float body = exp(-x * 18.0);

    // Fade out near top/bottom so it looks like a streak
    float tipFade = exp(-y * 2.5);

    float alpha = rainColor.a * body * tipFade;

    // Kill very transparent fragments (reduces "foggy blobs")
    if (alpha < 0.03)
        discard;

    FragColor = vec4(rainColor.rgb, alpha);
}
