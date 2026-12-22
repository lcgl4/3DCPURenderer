#include "mathfunctions.h"
#include "Entity.h"
#include "Camera.h"


Vec<float, 3> findMax3Vector(const std::vector<Vec<float, 3>>& v)
{
    Vec<float, 3> maxPt = v[0];
    for (int i = 1; i < v.size(); i++) {
        if (maxPt.x < v[i].x)
            maxPt.x = v[i].x;
        if (maxPt.y < v[i].y)
            maxPt.y = v[i].y;
        if (maxPt.z < v[i].z)
            maxPt.z = v[i].z;
    }
    return maxPt;
}
Vec<float, 3> findMin3Vector(const std::vector<Vec<float, 3>>& v)
{
    Vec<float, 3> minPt = v[0];
    for (int i = 1; i < v.size(); i++) {
        if (minPt.x > v[i].x)
            minPt.x = v[i].x;
        if (minPt.y > v[i].y)
            minPt.y = v[i].y;
        if (minPt.z > v[i].z)
            minPt.z = v[i].z;
    }
    return minPt;
}

//spreading 10 bits into every 3rd bit
uint32_t expand(uint32_t v) {
    v = (v | (v << 16)) & 0x030000FF;
    v = (v | (v << 8)) & 0x0300F00F;
    v = (v | (v << 4)) & 0x030C30C3;
    v = (v | (v << 2)) & 0x09249249;
    return v;
}
uint32_t morton3d(uint32_t x, uint32_t y, uint32_t z) {
    return (expand(x) << 2) | (expand(y) << 1) | expand(z);
}

AABB makeAABBFromMinMax(Vec<float, 3> minPt, Vec<float, 3> maxPt)
{
    AABB box;
    box.pts.push_back({ minPt.x, minPt.y, minPt.z });
    box.pts.push_back({ maxPt.x, minPt.y, minPt.z });
    box.pts.push_back({ maxPt.x, maxPt.y, minPt.z });
    box.pts.push_back({ minPt.x, maxPt.y, minPt.z });

    box.pts.push_back({ minPt.x, minPt.y, maxPt.z });
    box.pts.push_back({ maxPt.x, minPt.y, maxPt.z });
    box.pts.push_back({ maxPt.x, maxPt.y, maxPt.z });
    box.pts.push_back({ minPt.x, maxPt.y, maxPt.z });

    box.edges = {
    {0, 1}, {1, 2}, {2, 3}, {3, 0},
    {4, 5}, {5, 6}, {6, 7}, {7, 4},
    {0, 4}, {1, 5}, {2, 6}, {3, 7}
    };

    return box;
}

void normalizeFrustumPlanes(std::array<Vec<float, 4>, 6>& planes)
{
    for (int j = 0; j < planes.size(); j++) {
        float denom = sqrt(planes[j].x * planes[j].x + planes[j].y * planes[j].y + planes[j].z * planes[j].z);
        for (int i = 0; i < 4; i++) {
            planes[j][i] /= denom;
        }

    }
}

AABB mergeAABB(const AABB& a, const AABB& b) {
    Vec<float, 3> minPt = findMin3Vector(a.pts);
    Vec<float, 3> minB = findMin3Vector(b.pts);
    Vec<float, 3> maxPt = findMax3Vector(a.pts);
    Vec<float, 3> maxB = findMax3Vector(b.pts);

    Vec<float, 3> low = { std::min(minPt.x, minB.x), std::min(minPt.y, minB.y), std::min(minPt.z, minB.z) };
    Vec<float, 3> high = { std::max(maxPt.x, maxB.x), std::max(maxPt.y, maxB.y), std::max(maxPt.z, maxB.z) };
    return makeAABBFromMinMax(low, high);
}

FClippingOutcome AABBFrustumTest(FrustumPlanes fp, AABB b)
{
    FClippingOutcome result = Inside;
    Vec<float, 3> bmax= findMax3Vector(b.pts);
    Vec<float, 3> bmin= findMin3Vector(b.pts);
    for (int i = 0; i < fp.planes.size(); i++) {

        Vec<float,3> pv(fp.planes[i].x > 0 ? bmax.x : bmin.x, fp.planes[i].y > 0 ? bmax.y : bmin.y, fp.planes[i].z > 0 ? bmax.z : bmin.z);

        Vec<float, 3> nv(fp.planes[i].x < 0 ? bmax.x : bmin.x, fp.planes[i].y < 0 ? bmax.y : bmin.y, fp.planes[i].z < 0 ? bmax.z : bmin.z);
        if (dot(Vec<float, 4>(pv, 1), fp.planes[i]) < 0)
        {
            return Outside;
        }
        if (dot(Vec<float, 4>(nv, 1), fp.planes[i]) < 0)
        {
            result = Intersecting;
        }
    }

    return result;
}

bool pointInTriangle(const Vec<float, 3>& a, const Vec<float, 3>& b, const Vec<float, 3>& c, const Vec<float, 2>& p, Vec<float, 3>& w)
{
    Vec<float, 2> ab = { b.x - a.x, b.y - a.y };
    Vec<float, 2> ac = { c.x - a.x, c.y - a.y };
    Vec<float, 2> ap = { p.x - a.x, p.y - a.y };

    float d00 = dot(ab, ab);
    float d01 = dot(ab, ac);
    float d11 = dot(ac, ac);
    float d20 = dot(ap, ab);
    float d21 = dot(ap, ac);

    float denom = d00 * d11 - d01 * d01;

    float u = (d11 * d20 - d01 * d21) / denom;
    float v = (d00 * d21 - d01 * d20) / denom;

    w.x = 1.f - u - v;//a 
    w.y = u;//b
    w.z = v;//c

    return (u >= 0.0) && (v >= 0.0) && (u + v <= 1.0);
}

bool isClockwise(const Vec<float, 4>& a, const Vec<float, 4>& b, const Vec<float, 4>& c) {

    Vec<float, 2> ab = { b.x - a.x, b.y - a.y };
    Vec<float, 2> ac = { c.x - a.x, c.y - a.y };


    if (cross(ab, ac) < 0.f) {
        return true;
    }
    return false;
}

coordinateBlock getRBlock(Vertex t[])
{
    return {
        (int)std::floor(std::min({t[0].v.x, t[1].v.x, t[2].v.x})),
        (int)std::floor(std::min({t[0].v.y, t[1].v.y, t[2].v.y})),
        (int)std::ceil(std::max({t[0].v.x, t[1].v.x, t[2].v.x})),
        (int)std::ceil(std::max({t[0].v.y, t[1].v.y, t[2].v.y}))
    };
}

Vec<float, 4> multiply(const Mat4& M, const Vec<float, 4>& v)
{
    return {
        M.m[0] * v.x + M.m[1] * v.y + M.m[2] * v.z + M.m[3] * v.w,
        M.m[4] * v.x + M.m[5] * v.y + M.m[6] * v.z + M.m[7] * v.w,
        M.m[8] * v.x + M.m[9] * v.y + M.m[10] * v.z + M.m[11] * v.w,
        M.m[12] * v.x + M.m[13] * v.y + M.m[14] * v.z + M.m[15] * v.w
    };
}

Quaternion multiply(const Quaternion& a, const Quaternion& b)
{
    return {
        a.s * b.s - a.x * b.x - a.y * b.y - a.z * b.z,
        a.s * b.x + a.x * b.s + a.y * b.z - a.z * b.y,
        a.s * b.y - a.x * b.z + a.y * b.s + a.z * b.x,
        a.s * b.z + a.x * b.y - a.y * b.x + a.z * b.s
    };
}

void rotate(Vec<float, 4>& vertex, const Mat4& r) {

    vertex = multiply(r, vertex);
}

void normalizeNormal(Vec<float, 3>& n) {
    float length = sqrt(dot(n, n));

    if (length == 0) {
        n = { 0,0,0 };
    }
    else {
        n = {n.x / length, n.y / length, n.z / length};
    }
}

void calculateUV(float& u, float& v, Vertex t[], const Vec<float, 3>& weights) {
    float uInter = weights.x * (t[0].vt.x / t[0].v.w) + weights.y * (t[1].vt.x / t[1].v.w) + weights.z * (t[2].vt.x / t[2].v.w);
    float vInter = weights.x * (t[0].vt.y / t[0].v.w) + weights.y * (t[1].vt.y / t[1].v.w) + weights.z * (t[2].vt.y / t[2].v.w);

    float wInter = weights.x * (1 / t[0].v.w) + weights.y * (1 / t[1].v.w) + weights.z * (1 / t[2].v.w);

    u = uInter / wInter;
    v = 1.0f - (vInter / wInter);
}

void interpolateNormals(Vec<float, 3>& normals, Vertex t[], const Vec<float, 3>& weights) {
    float xInter = weights.x * (t[0].vn.x / t[0].v.w) + weights.y * (t[1].vn.x / t[1].v.w) + weights.z * (t[2].vn.x / t[2].v.w);
    float yInter = weights.x * (t[0].vn.y / t[0].v.w) + weights.y * (t[1].vn.y / t[1].v.w) + weights.z * (t[2].vn.y / t[2].v.w);
    float zInter = weights.x * (t[0].vn.z / t[0].v.w) + weights.y * (t[1].vn.z / t[1].v.w) + weights.z * (t[2].vn.z / t[2].v.w);

    float wInter = weights.x * (1 / t[0].v.w) + weights.y * (1 / t[1].v.w) + weights.z * (1 / t[2].v.w);

    normals = {xInter / wInter, yInter / wInter, zInter / wInter };
    normalizeNormal(normals);
}

void applyLighting(uint32_t& colour, const float& intensity) {

    uint32_t a = (colour >> 24) & 0xFF;
    uint32_t r = (colour >> 16) & 0xFF;
    uint32_t g = (colour >> 8) & 0xFF;
    uint32_t b = colour & 0xFF;

    r = static_cast<uint32_t>(r * intensity);
    g = static_cast<uint32_t>(g * intensity);
    b = static_cast<uint32_t>(b * intensity);

    r = std::min(255u, r);
    g = std::min(255u, g);
    b = std::min(255u, b);

    colour = (a << 24) | (r << 16) | (g << 8) | b;
}

Vec<float, 3> NDCtoPixels(Vec<float, 4>& vertex, int width, int height) {
    return Vec<float, 3>((vertex.x + 1.f) / 2.f * width, (1 - (vertex.y + 1.f) / 2.f) * height, vertex.z);
}

void normalizeCoordinates(Vec<float, 4>& vertex) {

    vertex.x = vertex.x / vertex.w;
    vertex.y = vertex.y / vertex.w;
    vertex.z = vertex.z / vertex.w;
}

int keepVertex(const Vec<float, 4>& t) {
    if (t.x < -1.0f || t.x > 1.0f) {
        return 0;
    }

    if (t.y < -1.0f || t.y > 1.0f) {
        return 0;
    }

    return 1;
}

bool isInside(const Vec<float, 4>& p, ClipPlane plane) {
    switch (plane) {
    case Left:
        return p.x >= -1.0f;
    case Right:
        return p.x <= 1.0f;
    case Bottom:
        return p.y >= -1.0f;
    case Top:
        return p.y <= 1.0f;
    case Near:
        return p.w >= 0.1f;
    }
    return false;
}

bool isInsideClipSpace(const Vec<float, 4>& p, ClipPlane plane) {
    switch (plane) {
    case Left:
        return p.x >= -p.w;
    case Right:
        return p.x <= p.w;
    case Bottom:
        return p.y >= -p.w;
    case Top:
        return p.y <= p.w;
    case Near:
        return p.w >= 0.0f;
    }
    return false;
}

Vertex getIntersection(const Vertex& s, const Vertex& p, ClipPlane plane) {

    float t = 0.0f;
    switch (plane) {
    case Left:
        t = (-1.0f - s.v.x) / (p.v.x - s.v.x);
        break;
    case Right:
        t = (1.0f - s.v.x) / (p.v.x - s.v.x);
        break;
    case Bottom:
        t = (-1.0f - s.v.y) / (p.v.y - s.v.y);
        break;
    case Top:
        t = (1.0f - s.v.y) / (p.v.y - s.v.y);
        break;
    case Near:
        t = (0.1f - s.v.w) / (p.v.w - s.v.w);
        break;
    }

    Vec<float, 4> intersect = {
        s.v.x + t * (p.v.x - s.v.x),
        s.v.y + t * (p.v.y - s.v.y),
        s.v.z + t * (p.v.z - s.v.z),
        s.v.w + t * (p.v.w - s.v.w)
    };

    if (plane == Left)   intersect.x = -1.0f;
    if (plane == Right)  intersect.x = 1.0f;
    if (plane == Bottom) intersect.y = -1.0f;
    if (plane == Top)    intersect.y = 1.0f;
    if (plane == Near)   intersect.w = 0.1f;

    Vec<float, 2> intersectVt = { s.vt.x + t * (p.vt.x - s.vt.x), s.vt.y + t * (p.vt.y - s.vt.y) };
    Vec<float, 3> intersectVn = { s.vn.x + t * (p.vn.x - s.vn.x), s.vn.y + t * (p.vn.y - s.vn.y), s.vn.z + t * (p.vn.z - s.vn.z) };

    return { intersect, intersectVt, intersectVn };
}

Vec<float, 4> getIntersection(const Vec<float, 4>& s, const Vec<float, 4>& p, ClipPlane plane) {
    float t = 0.0f;
    float denom = 1.0f;

    switch (plane) {
    case Left:
        denom = (p.x - s.x) + (p.w - s.w);
        t = (std::abs(denom) > 0.01f) ? (-s.x - s.w) / denom : 0.0f;
        break;
    case Right:
        denom = (p.x - s.x) - (p.w - s.w);
        t = (std::abs(denom) > 0.01f) ? (s.w - s.x) / denom : 0.0f;
        break;
    case Bottom:
        denom = (p.y - s.y) + (p.w - s.w);
        t = (std::abs(denom) > 0.01f) ? (-s.y - s.w) / denom : 0.0f;
        break;
    case Top:
        denom = (p.y - s.y) - (p.w - s.w);
        t = (std::abs(denom) > 0.01f) ? (s.w - s.y) / denom : 0.0f;
        break;
    case Near:
        denom = (p.w - s.w);
        t = (std::abs(denom) > 0.01f) ? (0.1f - s.w) / denom : 0.0f;
        break;
    }

    if (t > 1.0f) {
        t = 1.0f;
    }
    else if (t < 0.0f) {
        t = 0.0f;
    }

    return {
        s.x + t * (p.x - s.x),
        s.y + t * (p.y - s.y),
        s.z + t * (p.z - s.z),
        s.w + t * (p.w - s.w)
    };
}

std::vector<Vertex> clipTriangle(const std::vector<Vertex>& triangle) {
    std::vector<Vertex> outputs = triangle;
    ClipPlane planes[] = { Left, Right, Bottom, Top };

    for (int i = 0; i < PLANES_NUMBER; i++) {
        if (outputs.empty()) break;

        std::vector<Vertex> inputs = outputs;
        outputs.clear();

        for (int j = 0; j < inputs.size(); j++) {
            bool a = isInside(inputs[j].v, planes[i]);
            int ind = j + 1;
            if (ind > inputs.size() - 1) {
                ind = 0;
            }

            bool b = isInside(inputs[ind].v, planes[i]);

            if (a && b) {
                outputs.push_back(inputs[ind]);
            }
            else if (!a && b) {
                outputs.push_back(getIntersection(inputs[j], inputs[ind], planes[i]));
                outputs.push_back(inputs[ind]);
            }
            else if (a && !b) {
                outputs.push_back(getIntersection(inputs[j], inputs[ind], planes[i]));
            }
        }

    }
    return outputs;
}

bool clipAABB(Vec<float, 4>& s, Vec<float, 4>& p, ClipPlane plane) {
    bool sIn = isInsideClipSpace(s, plane);
    bool pIn = isInsideClipSpace(p, plane);

    if (!sIn && !pIn) {
        return false;
    }
    if (sIn && pIn) {
        return true;
    }

    Vec<float, 4> inter = getIntersection(s, p, plane);
    if (!sIn) {
        s = inter;
    }
    else {
        p = inter;
    }
    return true;
}

std::vector<Vertex> clipNear(const std::vector<Vertex>& polygon) {
    std::vector<Vertex> outputs;
    for (size_t j = 0; j < polygon.size(); j++) {
        bool a = isInside(polygon[j].v, Near);
        size_t ind = (j + 1) % polygon.size();
        bool b = isInside(polygon[ind].v, Near);

        if (a && b) { outputs.push_back(polygon[ind]); }
        else if (!a && b) {
            outputs.push_back(getIntersection(polygon[j], polygon[ind], Near));
            outputs.push_back(polygon[ind]);
        }
        else if (a && !b) {
            outputs.push_back(getIntersection(polygon[j], polygon[ind], Near));
        }
    }

    return outputs;
}

void updateRenderableClusters(Entity& object, int i, Camera& camera, std::vector<std::array<Vertex, 3>>& triangles, Mat4& projection, int width, int height, const std::vector<int>& clusterInd)
{

    std::vector <Vec<float, 4>> projected;
    projected.reserve(object.getVerticesCount());
    triangles.reserve(triangles.size() + object.getFacesCount());

    Mat4 model = object.getInstanceModelMatrix(i);
    Mat4 view = camera.getViewMatrix();
    Mat4 MVP = projection * view * model;


    for (int i = 0; i < object.getVerticesCount(); i++) {

        Vec<float, 4> vertex = { object.getVertexByIndex(i) , 1 };
        //Vec<float, 4> Vworld = multiply(model, vertex);
        //Vec<float, 4> Vview = multiply(view, Vworld);
        Vec<float, 4> Vclip = multiply(MVP, vertex);

        projected.push_back(Vclip);
    }


    for (int i = 0; i < object.getFacesCount(); i++) {
        Vec <int, 3> cFace = object.getFaceByIndex(i);

        Vec<int, 3> vtFace = object.getVtFaceByIndex(i);

        Vec<int, 3> vnFace = object.getVnFaceByIndex(i);

        Vertex v0(projected[cFace.x], object.getVtByIndex(vtFace.x), object.getVnByIndex(vnFace.x));
        Vertex v1(projected[cFace.y], object.getVtByIndex(vtFace.y), object.getVnByIndex(vnFace.y));
        Vertex v2(projected[cFace.z], object.getVtByIndex(vtFace.z), object.getVnByIndex(vnFace.z));

        std::vector<Vertex> polygon = { v0, v1, v2 };

        polygon = clipNear(polygon);

        if (polygon.empty()) continue;

        bool clip = false;
        for (int j = 0; j < polygon.size(); j++) {
            normalizeCoordinates(polygon[j].v);
            if (!keepVertex(polygon[j].v)) {
                clip = true;
            }
        }

        if (clip) {
            polygon = clipTriangle(polygon);
        }


        std::vector<Vertex> pixelPoints;
        for (int k = 0; k < polygon.size(); k++) {
            pixelPoints.push_back({ { NDCtoPixels(polygon[k].v, width, height), polygon[k].v.w },  polygon[k].vt, polygon[k].vn});
        }

        if (pixelPoints.size() >= 3) {

            for (int k = 1; k < pixelPoints.size() - 1; ++k) {
                std::array<Vertex, 3> tri = { pixelPoints[0], pixelPoints[k], pixelPoints[k + 1] };
                triangles.push_back(tri);
            }
        }
    }
}

void updateRenderable(Entity& object, int i, Camera& camera, std::vector<std::array<Vertex, 3>>& triangles, Mat4& projection, int width, int height)
{

    std::vector <Vec<float, 4>> projected;
    projected.reserve(object.getVerticesCount());
    triangles.reserve(triangles.size() + object.getFacesCount());

    Mat4 model = object.getInstanceModelMatrix(i);
    Mat4 view = camera.getViewMatrix();
    Mat4 MVP = projection * view * model;


    for (int i = 0; i < object.getVerticesCount(); i++) {

        Vec<float, 4> vertex = { object.getVertexByIndex(i) , 1 };
        //Vec<float, 4> Vworld = multiply(model, vertex);
        //Vec<float, 4> Vview = multiply(view, Vworld);
        Vec<float, 4> Vclip = multiply(MVP, vertex);

        projected.push_back(Vclip);
    }


    for (int i = 0; i < object.getFacesCount(); i++) {
        Vec <int, 3> cFace = object.getFaceByIndex(i);

        Vec<int, 3> vtFace = object.getVtFaceByIndex(i);

        Vec<int, 3> vnFace = object.getVnFaceByIndex(i);

        Vertex v0(projected[cFace.x], object.getVtByIndex(vtFace.x), object.getVnByIndex(vnFace.x));
        Vertex v1(projected[cFace.y], object.getVtByIndex(vtFace.y), object.getVnByIndex(vnFace.y));
        Vertex v2(projected[cFace.z], object.getVtByIndex(vtFace.z), object.getVnByIndex(vnFace.z));

        std::vector<Vertex> polygon = { v0, v1, v2 };

        polygon = clipNear(polygon);

        if (polygon.empty()) continue;

        bool clip = false;
        for (int j = 0; j < polygon.size(); j++) {
            normalizeCoordinates(polygon[j].v);
            if (!keepVertex(polygon[j].v)) {
                clip = true;
            }
        }

        if (clip) {
            polygon = clipTriangle(polygon);
        }


        std::vector<Vertex> pixelPoints;
        for (int k = 0; k < polygon.size(); k++) {
            pixelPoints.push_back({ { NDCtoPixels(polygon[k].v, width, height), polygon[k].v.w },  polygon[k].vt, polygon[k].vn});
        }

        if (pixelPoints.size() >= 3) {

            for (int k = 1; k < pixelPoints.size() - 1; ++k) {
                std::array<Vertex, 3> tri = { pixelPoints[0], pixelPoints[k], pixelPoints[k + 1] };
                triangles.push_back(tri);
            }
        }
    }
}

void projectWireframe(Camera& camera, Mat4& projection, int width, int height, std::vector<AABB>& Wpoints, AABB aabb)
{

    std::vector <Vec<float, 4>> pAABB;


    pAABB.reserve(8);

    Mat4 view = camera.getViewMatrix();
    Mat4 MV = projection * view;

    for (int i = 0; i < 8; i++) {
        pAABB.push_back({ aabb.pts[i] , 1});
        pAABB[i] = multiply(MV, pAABB[i]);
    }

    const ClipPlane planes[] = { Near, Left, Right, Bottom, Top };

    AABB aabbfinal;
    for (int e = 0; e < 12; ++e) {
        Vec<float, 4> a = pAABB[aabb.edges[e][0]];
        Vec<float, 4> b = pAABB[aabb.edges[e][1]];

        bool visible = true;
        for (int j = 0; j < PLANES_NUMBER; j++) {
            if (!clipAABB(a, b, planes[j])) {
                visible = false;
                break;
            }
        }

        if (!visible) {
            continue;
        }

        normalizeCoordinates(a);
        normalizeCoordinates(b);

        Vec<float, 3> pxA = NDCtoPixels(a, width, height);
        Vec<float, 3> pxB = NDCtoPixels(b, width, height);

        int x0 = static_cast<int>(aabbfinal.pts.size());
        aabbfinal.pts.push_back(pxA);
        int x1 = static_cast<int>(aabbfinal.pts.size());
        aabbfinal.pts.push_back(pxB);
        aabbfinal.edges.push_back({ x0, x1 });
    }

    Wpoints.push_back(aabbfinal);


}


void normalizeQuaternion(Quaternion& q)
{
    float len = std::sqrt(
        q.s * q.s +
        q.x * q.x +
        q.y * q.y +
        q.z * q.z
    );

    if (len == 0) {
        q = { 1,0,0,0 };
        return;
    }

    q.s /= len;
    q.x /= len;
    q.y /= len;
    q.z /= len;
}

Quaternion axisAngle(Vec<float, 3> p, float angle)
{

    float len = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
    if (len == 0.0f)
        return { 1, 0, 0, 0 };

    float inv = 1.0f / len;
    p.x *= inv;
    p.y *= inv;
    p.z *= inv;

    float half = angle * 0.5f;
    float s = std::sin(half);

    return {
        std::cos(half),
        p.x * s,
        p.y * s,
        p.z * s
    };
}

Vec<float, 3> rotateVector(Quaternion q, Vec<float, 3> v)
{
    Quaternion vq = { 0, v.x, v.y, v.z };

    Quaternion qConj = { q.s, -q.x, -q.y, -q.z };

    Quaternion result = multiply(multiply(q, vq), qConj);

    return { result.x, result.y, result.z };
}