#include "Renderer.h"


Renderer::Renderer(int width, int height, uint32_t* buffer)
{
	this->width = width;
	this->height = height;
	this->buffer = buffer;
    this->primitivesCount = 0;


	float tangent = std::tan(FOV / 2);
	float right = FRONT * tangent;
	float aspect = (float)width / (float)height;
	float top = right / aspect;

	projection = {
	FRONT / right, 0, 0, 0,
	0, FRONT / top, 0, 0,
	0, 0, -(BACK + FRONT) / (BACK - FRONT), -1,
	0, 0, -(2 * BACK * FRONT) / (BACK - FRONT), 0
	};

	depthbuffer = new float[width * height];

}

Renderer::~Renderer()
{
	delete[] depthbuffer;
}

void Renderer::renderScene(Scene& s, bool wireframe)
{
    clearDepthBuffer();
    primitivesCount = 0;
    std::vector <std::vector <AABB>> clusters;


    Mat4 VP = projection * s.getSceneCamera().getViewMatrix();
    FrustumPlanes planes = { VP };
    BVHTree tree = s.getBVHTree();
    std::vector<Node*> renderables = tree.returnObjectsInFrustum(planes);

    for (int i = 0; i < renderables.size();  i++) {
        Entity* e = renderables[i]->p.model;
        int instanceNum = renderables[i]->p.instInd;
        updateRenderable(*e, instanceNum, s.getSceneCamera(), triangles, projection, width, height);
        if (wireframe) {
            clusters.push_back(e->getInstanceWorldSpaceClustersWireframe(instanceNum));
        }

        rasterize(*e, s.getLightDir());
    }

    
    /*
	for (int i = 0; i < s.getNumberOfObjectsContained(); i++) {
        Entity* e = &s.getSceneObjectByIndex(i);
        for(int j=0;j<e->getInstancesCount();j++)
        {
            updateRenderable(*e, j, s.getSceneCamera(), triangles, projection, width, height);
            if (wireframe) {
                clusters.push_back(e->getInstanceWorldSpaceClustersWireframe(j));
            }

        }

		rasterize(s.getSceneObjectByIndex(i), s.getLightDir());
	}
    */
    if (wireframe) {
        std::vector<Node> treeNodes = tree.getTreeNodes();
        for (int i = 0; i < treeNodes.size(); i++) {
            projectWireframe(s.getSceneCamera(), projection, width, height, Wpoints, treeNodes[i].box);
        }
        for (int i = 0; i < clusters.size(); i++) {
            for (int j = 0; j < clusters[i].size(); j++) {
                projectWireframe(s.getSceneCamera(), projection, width, height, Wpoints, clusters[i][j]);
            }
        }

        printWireframe();
        Wpoints.clear();
    }
}

int Renderer::getPrimitivesCount()
{
    return primitivesCount;
}

void Renderer::clearDepthBuffer() {
    for (int i = 0; i < width * height; i++)
        depthbuffer[i] = 300.f;//for now checking against hardcoded huge number
}

void Renderer::printTriangle(Vertex triangle[], uint32_t colour, Material* mat, const Vec<float, 3>& LightDir) {

    coordinateBlock c = getRBlock(triangle);

    int startY = std::max(0, c.minY);
    int endY = std::min(height, c.maxY);
    int startX = std::max(0, c.minX);
    int endX = std::min(width, c.maxX);

    Vec<float, 3> weights;

    for (int i = startY; i < endY; i++) {
        for (int j = startX; j < endX; j++) {

            if (pointInTriangle(triangle[0].v, triangle[1].v, triangle[2].v, { j + 0.5f,i + 0.5f }, weights)) {

                float depth = dot({ triangle[0].v.z, triangle[1].v.z, triangle[2].v.z }, weights);


                if (depth < depthbuffer[width * i + j]) {
                    depthbuffer[width * i + j] = depth;
                    //pseudo fragment shading below
                    uint32_t pixelcolour = colour;


                    if (mat != nullptr) {//has a texture
                        float u, v;

                        calculateUV(u, v, triangle, weights);

                        pixelcolour = mat->returnColourAtUV(u, v);
                    }
                    Vec<float, 3> normals;
                    interpolateNormals(normals, triangle, weights);
                    float diffuse = dot(normals, LightDir);
                    if (diffuse < 0) {
                        diffuse = 0.0f;
                    }
                    float intensity = AMBIENT_LIGHT + (1.0f - AMBIENT_LIGHT) * diffuse;
                    applyLighting(pixelcolour, intensity);

                    buffer[width * i + j] = pixelcolour;

                }

            }
        }

    }
}

void Renderer::printWireframe() {
    //Bresenham's Line Algorithm
    for (int i = 0; i < Wpoints.size(); i++) {

        for (int j = 0; j < Wpoints[i].edges.size(); j++) {
            int xStart = ceil(Wpoints[i].pts[Wpoints[i].edges[j][0]].x);
            int yStart = ceil(Wpoints[i].pts[Wpoints[i].edges[j][0]].y);
            int xEnd = floor(Wpoints[i].pts[Wpoints[i].edges[j][1]].x);
            int yEnd = floor(Wpoints[i].pts[Wpoints[i].edges[j][1]].y);

            Vec<int, 2> x0 = { xStart,  yStart };
            Vec<int, 2> x1 = { xEnd, yEnd };


            float z0 = Wpoints[i].pts[Wpoints[i].edges[j][0]].z;
            float z1 = Wpoints[i].pts[Wpoints[i].edges[j][1]].z;

            int dx = abs(x0.x - x1.x);
            int dy = abs(x0.y - x1.y);
            int stepsNum = std::max(dx, dy);
            int sx = (x0.x < x1.x) ? 1 : -1;
            int sy = (x0.y < x1.y) ? 1 : -1;
            int err = dx - dy;

            while (true) {
                float t = 0.0f;
                if (stepsNum > 0) {
                    int dist = std::max(std::abs(x0.x - xStart), std::abs(x0.y - yStart));
                    t = static_cast<float>(dist) / static_cast<float>(stepsNum);
                }
                float depth = z0 + t * (z1 - z0);

                if (x0.x >= 0 && x0.x < width && x0.y >= 0 && x0.y < height)
                {
                    if (depth <= depthbuffer[width * x0.y + x0.x]) {
                        depthbuffer[width * x0.y + x0.x] = depth;
                        buffer[width * x0.y + x0.x] = 0xFFFFFFFF;
                    }
                }

                if ((x0.x == x1.x) && (x0.y == x1.y)) break;
                int e2 = 2 * err;
                if (e2 > -dy) { 
                    err -= dy; x0.x += sx;
                }
                if (e2 < dx) { 
                    err += dx; x0.y += sy;
                }
            }

        }
    }
}

void Renderer::rasterize(Entity& object, const Vec<float, 3>& LightDir)
{
    uint32_t colours[] = { GREEN, BLUE };
    Material* mat = object.getMaterial();

    for (int i = 0; i < triangles.size(); i++) {

        //backface culling for counterclockwise
        if (isClockwise(triangles[i].data()[0].v, triangles[i].data()[1].v, triangles[i].data()[2].v))
        {
            primitivesCount++;
            printTriangle(triangles[i].data(), colours[i % 2], mat, LightDir);
        }

    }

    triangles.clear();
}
