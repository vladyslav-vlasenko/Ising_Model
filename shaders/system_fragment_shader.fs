#version 460 core

in vec2 TexCoord;
out vec4 FragColor;
uniform isampler2D SysTex;

void main()
{
	ivec2 SysSpins = texture(SysTex, TexCoord).rg;
	if(SysSpins.g == 1)
	{
		FragColor = vec4(0.0f, 1.0f, 0.0f, 1.0f);
	}
	if(SysSpins.g == -1)
	{
		FragColor = vec4(1.0f, 0.0f, 0.0f, 1.0f);
	}
}