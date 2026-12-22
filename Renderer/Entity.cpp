#include "Entity.h"

Entity::Entity(Material* material)
{
	this->material = material;
	this->hasClusters = false;

}

Entity::~Entity()
{
}

void Entity::setMesh(const std::vector < Vec <int, 3> >& faces, const std::vector < Vec<float, 3> >& vertices, const std::vector < Vec <int, 3> >& vtfaces, const std::vector < Vec<float, 2> >& vts, const std::vector < Vec <int, 3> >& vnfaces, const std::vector < Vec<float, 3> >& vns)
{
	this->mesh.v = vertices;
	this->mesh.f = faces;
	this->mesh.vt = vts;
	this->mesh.fvt = vtfaces;
	this->mesh.vn = vns;
	this->mesh.fvn = vnfaces;

	if (mesh.f.size() > 255) {
		this->hasClusters = true;

		divideIntoClusters();
		markClusters();

	}

}

int Entity::getVerticesCount()
{
	return this->mesh.v.size();
}

int Entity::getFacesCount()
{
	return this->mesh.f.size();
}

int Entity::getInstancesCount()
{
	return instances.size();
}

void Entity::addInstance(Vec<float, 3> position)
{
	Transform transform;
	transform.position = position;
	transform.scale = { 1,1,1 };
	transform.rotation = { 1, 0, 0, 0 };
	instances.push_back(transform);
}

Transform& Entity::getInstanceTransformByIndex(int i)
{
	return this->instances[i];
}


Vec <float, 3> Entity::getVertexByIndex(int i)
{
	return mesh.v[i];
}

Vec<float, 2> Entity::getVtByIndex(int i)
{
	return mesh.vt[i];
}

Vec<float, 3> Entity::getVnByIndex(int i)
{
	return mesh.vn[i];
}

Vec<int, 3> Entity::getFaceByIndex(int i)
{
	return mesh.f[i];
}

Vec<int, 3> Entity::getVtFaceByIndex(int i)
{
	return mesh.fvt[i];
}

Vec<int, 3> Entity::getVnFaceByIndex(int i)
{
	return mesh.fvn[i];
}

Material* Entity::getMaterial()
{
	return this->material;
}

void Entity::moveInstance(Vec<float, 3> offset, int i)
{
	instances[i].position = instances[i].position + offset;
}

void Entity::rotateInstance(Vec<float, 3> d, int i)
{
	Quaternion qx = axisAngle({ 1, 0, 0 }, d.x);
	Quaternion qy = axisAngle({ 0, 1, 0 }, d.y);
	Quaternion qz = axisAngle({ 0, 0, 1 }, d.z);

	Quaternion delta = multiply(qz, multiply(qy, qx));

	instances[i].rotation = multiply(delta, instances[i].rotation);
	normalizeQuaternion(instances[i].rotation);
}

void Entity::setInstanceScale(Vec<float, 3> d, int i)
{
	instances[i].scale = d;
}

Mat4 Entity::getInstanceModelMatrix(int i)
{
	return getInstanceTranslationMatrix(i) * getInstanceRotationMatrix(i) * getInstanceScaleMatrix(i);
}

AABB Entity::generateInstanceAABB(int i)
{

	Vec<float, 3> minPt = { BIGNUMBER, BIGNUMBER, BIGNUMBER };
	Vec<float, 3> maxPt = { -BIGNUMBER, -BIGNUMBER, -BIGNUMBER };

	for (int j = 0; j < mesh.v.size(); j++) {
		if (maxPt.x < mesh.v[j].x) 
			maxPt.x = mesh.v[j].x;
		if (maxPt.y < mesh.v[j].y) 
			maxPt.y = mesh.v[j].y;
		if (maxPt.z < mesh.v[j].z) 
			maxPt.z = mesh.v[j].z;

		if (minPt.x > mesh.v[j].x) 
			minPt.x = mesh.v[j].x;
		if (minPt.y > mesh.v[j].y) 
			minPt.y = mesh.v[j].y;
		if (minPt.z > mesh.v[j].z) 
			minPt.z = mesh.v[j].z;
	}


	return makeAABBFromMinMax(minPt, maxPt);
}

std::vector <AABB> Entity::getInstanceWorldSpaceClustersWireframe(int i)
{
	std::vector <AABB> boxes;
	boxes.reserve(clusters.size() * 8);//8 points in an AABB
	Mat4 M = getInstanceModelMatrix(i);
	for (int k = 0; k < clusters.size(); k++) {
		boxes.push_back(clusters[k].bounds);
		for (int j = 0; j < 8; j++) {
			boxes[k].pts[j] = { multiply(M, { boxes[k].pts[j], 1 }) };
		}
	}
	return boxes;
}

std::vector<AABB> Entity::getInstanceWorldSpaceClustersCulledWireframe(const int i, const std::vector<int>& v)
{
	std::vector <AABB> boxes;
	boxes.reserve(clusters.size() * 8);//8 points in an AABB
	Mat4 M = getInstanceModelMatrix(i);
	for (int k = 0; k < v.size(); k++) {
		boxes.push_back(clusters[v[k]].bounds);
		for (int j = 0; j < 8; j++) {
			boxes[k].pts[j] = { multiply(M, { boxes[k].pts[j], 1 }) };
		}
	}
	return boxes;
}

bool Entity::dividedIntoClusters()
{
	return hasClusters;
}

int Entity::getClustersCount()
{
	return clusters.size();
}

Mat4 Entity::getInstanceRotationMatrix(int i) {
	Quaternion q = instances[i].rotation;
	return {
		1 - 2 * q.y * q.y - 2 * q.z * q.z,         2 * q.x * q.y - 2 * q.s * q.z,                   2 * q.x * q.z + 2 * q.s * q.y,                   0,
		2 * q.x * q.y + 2 * q.s * q.z,              1 - 2 * q.x * q.x - 2 * q.z * q.z,             2 * q.y * q.z - 2 * q.s * q.x,                    0,
		2 * q.x * q.z - 2 * q.s * q.y,              2 * q.y * q.z + 2 * q.s * q.x,                   1 - 2 * q.x * q.x - 2 * q.y * q.y,              0,
		0,                                                    0,                                                         0,                                                          1
	};
}

Mat4 Entity::getInstanceTranslationMatrix(int i)
{
	Mat4 t;
	t.m[T_X] = instances[i].position.x;
	t.m[T_Y] = instances[i].position.y;
	t.m[T_Z] = instances[i].position.z;
	return t;
}

Mat4 Entity::getInstanceScaleMatrix(int i)
{
	Mat4 s = {
		instances[i].scale.x, 0, 0, 0,
		0, instances[i].scale.y, 0, 0,
		0, 0, instances[i].scale.z, 0,
		0, 0, 0, 1
	};
	return s;
}

void Entity::divideIntoClusters()
{
	int size = mesh.f.size();
	std::vector < Vec<float, 3> > centers;
	std::vector < FaceSort > sorted;
	centers.reserve(size);
	for (int i = 0; i < size; i++) {
		Vec<int, 3> face = mesh.f[i];

		Vec<float, 3>& p0 = mesh.v[face.x];
		Vec<float, 3>& p1 = mesh.v[face.y];
		Vec<float, 3>& p2 = mesh.v[face.z];

		centers.push_back({(p0.x + p1.x + p2.x) / 3.0f,	(p0.y + p1.y + p2.y) / 3.0f,	(p0.z + p1.z + p2.z) / 3.0f	});
	}

	Vec<float, 3> modelMax = findMax3Vector(centers);
	Vec<float, 3> modelMin = findMin3Vector(centers);

	for (int i = 0; i < centers.size(); i++) {
		Vec<int, 3> cell;
		for (int j = 0; j < 3; j++) {
			centers[i][j] = (centers[i][j] - modelMin[j]) / (modelMax[j] - modelMin[j] + ZEROGUARD);
			cell[j] = floor(centers[i][j] * CELLS);
			if (cell[j] >= CELLS) {
				cell[j] = CELLS - 1;
			}
		}
		sorted.push_back({ i, morton3d(cell.x, cell.y, cell.z) });
	}


	std::sort(sorted.begin(), sorted.end(), [](const FaceSort a, const FaceSort b) { return a.morton < b.morton; });

	std::vector<Vec<int, 3>> sf;
	std::vector<Vec<int, 3>> sfvt;
	std::vector<Vec<int, 3>> sfvn;
	sf.reserve(size);
	sfvt.reserve(size);
	sfvn.reserve(size);

	for (int i = 0; i < size; i++) {
		int ind = sorted[i].oldId;
		sf.push_back(mesh.f[ind]);
		sfvt.push_back(mesh.fvt[ind]);
		sfvn.push_back(mesh.fvn[ind]);
	}
	mesh.f = sf;
	mesh.fvt = sfvt;
	mesh.fvn = sfvn;

}

void Entity::markClusters()
{
	std::vector < Vec<float, 3> > interval;
	int count = 0;
	int i = 0;
	while (i < mesh.f.size()) {
		if (i + CLUSTER_SIZE >= mesh.f.size()) {
			count = mesh.f.size() - i;
		} 
		else {
			count = CLUSTER_SIZE;
		}
		for (int j = i; j < i+count; j++) {
			const Vec<int, 3>& face = mesh.f[j];

			interval.push_back(mesh.v[face.x]);
			interval.push_back(mesh.v[face.y]);
			interval.push_back(mesh.v[face.z]);

		}
		clusters.push_back({ i, count, makeAABBFromMinMax(findMin3Vector(interval), findMax3Vector(interval)) });
		interval.clear();

		i += CLUSTER_SIZE;
	}
}

