#pragma once
#define _USE_MATH_DEFINES

#include "Scene.h"
#include <algorithm>

#define FOV 45.f * (M_PI / 180.0)
#define FRONT 1.f
#define BACK 100.f
#define AMBIENT_LIGHT 0.25f
#define DEPTHBUFFER_CLEAR 300.0f



class Renderer
{
public:

	Renderer(int width, int height, uint32_t* buffer);
	~Renderer();
	void renderScene(Scene& s, bool wireframe);
	int getPrimitivesCount();
private:
	void rasterize(Entity& object, const Vec<float, 3>& LightDir);
	void replaceDepthBuffer();
	void printTriangle(Vertex triangle[], uint32_t colour, Material* mat, const Vec<float, 3>& LightDir);
	void printWireframe();
	void createDepthBuffer();


	std::vector<std::array<Vertex, 3>> triangles;
	std::vector<AABB> Wpoints;
	int primitivesCount;

	Mat4 projection;

	float* depthbuffer;
	float* prevdepthbuffer;
	uint32_t* buffer;

	int width;
	int height;

};

