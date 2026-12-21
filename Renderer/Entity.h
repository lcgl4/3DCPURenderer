#pragma once
#include <vector>
#include "mathfunctions.h"

//for translation matrix
#define T_X 3
#define T_Y 7
#define T_Z 11
#define BIGNUMBER 999.9f
#define ZEROGUARD 0.000000000001f
//must be power of 2
#define CELLS 1024
#define CLUSTER_SIZE 128


class Material;


struct FaceSort {
	int oldId;
	uint32_t morton;
	FaceSort(int id, uint32_t m) : oldId(id), morton(m) {}
};

struct Vertex {
	Vec<float, 4> v;
	Vec<float, 2> vt;
	Vec<float, 3> vn;
	Vertex(Vec<float, 4> iv, Vec<float, 2> ivt, Vec<float, 3> ivn) : v(iv), vt(ivt), vn(ivn) {}
};

struct AABB {
	std::vector<Vec<float, 3>> pts;
	std::vector<Vec<int, 2>> edges;
};

struct Cluster {
	int indOffset;
	int indCount;
	AABB bounds;
	Cluster(int offset, int count, AABB box) : indOffset(offset), indCount(count), bounds(box) {}
};

struct Mesh
{
	std::vector<Vec<float, 3>> v;
	std::vector<Vec<float, 2>> vt;
	std::vector<Vec<float, 3>> vn;

	std::vector<Vec<int, 3>> f;
	std::vector<Vec<int, 3>> fvt;
	std::vector<Vec<int, 3>> fvn;
};

struct Transform
{
	Vec<float, 3> position;
	Quaternion rotation;
	Vec<float, 3> scale;
};

class Entity
{
public:
	Entity(Material* material);
	~Entity();
	void setMesh(const std::vector < Vec <int, 3> >& faces, const std::vector < Vec<float, 3> >& vertices, const std::vector < Vec <int, 3> >& vtfaces, const std::vector < Vec<float, 2> >& vts, const std::vector < Vec <int, 3> >& vnfaces, const std::vector < Vec<float, 3> >& vns);
	int getVerticesCount();
	int getFacesCount();
	int getInstancesCount();
	void addInstance(Vec<float, 3> position);
	Transform& getInstanceTransformByIndex(int i);
	Vec <float, 3> getVertexByIndex(int i);
	Vec <float, 2> getVtByIndex(int i);
	Vec <float, 3> getVnByIndex(int i);
	Vec <int, 3> getFaceByIndex(int i);
	Vec <int, 3> getVtFaceByIndex(int i);
	Vec <int, 3> getVnFaceByIndex(int i);
	Material* getMaterial();
	void moveInstance(Vec<float, 3> offset, int i);
	void rotateInstance(Vec<float, 3> d, int i);
	void setInstanceScale(Vec<float, 3> d, int i);
	Mat4 getInstanceModelMatrix(int i);
	AABB generateInstanceAABB(int i);
	std::vector <AABB> getInstanceWorldSpaceClustersWireframe(int i);
	std::vector <AABB> getInstanceWorldSpaceClustersCulledWireframe(const int i, const std::vector<int>& v);
	bool dividedIntoClusters();
	int getClustersCount();
private:
	Mat4 getInstanceRotationMatrix(int i);
	Mat4 getInstanceTranslationMatrix(int i);
	Mat4 getInstanceScaleMatrix(int i);
	void divideIntoClusters();
	void markClusters();

	Material* material;
	Mesh mesh;
	std::vector<Transform> instances;
	std::vector<Cluster> clusters;
	bool hasClusters;
};

