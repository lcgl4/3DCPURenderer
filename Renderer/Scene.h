#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include "Camera.h"
#include "objReader.h"
#include "BVHTree.h"


#define ZEROGUARD 0.000000000001f

//must be power of 2
#define CELLS 1024

class Scene
{
public:
	Scene();
	~Scene();
	void loadSceneFromFile(const std::string name);
	Entity& getSceneObjectByIndex(const int i);
	Camera& getSceneCamera();
	BVHTree& getBVHTree();
	void rotateLightDir(const float x, const float z);
	void constructBVHTree();
	const Vec<float, 3>& getLightDir();
	int getNumberOfObjectsContained();
private:
	std::vector <Entity*> objects;
	Camera camera;
	Vec<float, 3> lightDir;
	BVHTree BVH;
};

