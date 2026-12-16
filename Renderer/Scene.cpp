#include "Scene.h"

Scene::Scene()
{
    lightDir = { 0.666f, 0.666f, 0.666f };
}

Scene::~Scene()
{
}

void Scene::loadSceneFromFile(const std::string name)
{
    
    std::ifstream file(name);

    if (!file.is_open()) {
        std::cerr << "error, can't open scene file" << std::endl;
        return;
    }

    std::string line;

    while (std::getline(file, line)) {

        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string name;


        ss >> name;
        Entity* entity = new Entity(loadMaterialFromFile(name));

        Vec<float, 3> position;

        loadEntityFromFile(name, *entity);


        while(ss >> position.x >> position.y >> position.z)
        {
            entity->addInstance(position);
        }

        objects.push_back(entity);
    }

    file.close();

    constructBVHTree();
}

Entity& Scene::getSceneObjectByIndex(const int i)
{
    return *objects[i];
}

Camera& Scene::getSceneCamera()
{
    return camera;
}

BVHTree& Scene::getBVHTree()
{
    return BVH;
}

void Scene::rotateLightDir(const float x, const float z)
{
    Vec<float, 3> xAxis = { 1.0f, 0.0f, 0.0f };
    Vec<float, 3> zAxis = { 0.0f, 0.0f, 1.0f };

    Quaternion rotQuat = axisAngle(xAxis, x);
    lightDir = rotateVector(rotQuat, lightDir);

    rotQuat = axisAngle(zAxis, z);
    lightDir = rotateVector(rotQuat, lightDir);

    normalizeNormal(lightDir);
}

void Scene::constructBVHTree()
{
    std::vector <AABB> boxes;
    std::vector <int> instanceNum;
    std::vector <Entity*> modelPointers;
    std::vector <Node*> nodes;
    std::vector <Vec<float, 3>> centers;


    for (int i = 0; i < objects.size(); i++) {
        for (int j = 0; j < objects[i]->getInstancesCount(); j++) {
            boxes.push_back(objects[i]->generateInstanceAABB(j));
            modelPointers.push_back(objects[i]);
            instanceNum.push_back(j);
            Mat4 M = objects[i]->getInstanceModelMatrix(j);
            int ind = boxes.size()-1;
            for (int k = 0; k < boxes[ind].pts.size(); k++) {
                boxes[ind].pts[k] = { multiply(M, { boxes[ind].pts[k], 1 }) };
            }
            Vec<float, 3> maxPt = findMax3Vector(boxes[ind].pts);
            Vec<float, 3> minPt = findMin3Vector(boxes[ind].pts);

            centers.push_back({ 0.5f * (maxPt.x + minPt.x),  0.5f * (maxPt.y + minPt.y),  0.5f * (maxPt.z + minPt.z) });
        }
    }
    Vec<float, 3> worldMax = findMax3Vector(centers);
    Vec<float, 3> worldMin = findMin3Vector(centers);
    for (int i = 0; i < centers.size(); i++) {
        Vec<int, 3> cell;
        for (int j = 0; j < 3; j++) {
            centers[i][j] = (centers[i][j] - worldMin[j]) / (worldMax[j] - worldMin[j] + ZEROGUARD);
            cell[j] = floor(centers[i][j] * CELLS);
            if (cell[j] >= CELLS) {
                cell[j] = CELLS - 1;
            }
        }
        nodes.push_back(new Node {morton3d(cell.x, cell.y, cell.z), boxes[i], modelPointers[i], instanceNum[i]});
    }
    std::sort(nodes.begin(), nodes.end(), [](const Node* a, const Node* b) {
        return a->id < b->id; });

    BVH.build(nodes);

}

const Vec<float, 3>& Scene::getLightDir()
{
    return lightDir;
}

int Scene::getNumberOfObjectsContained()
{
    return objects.size();
}
