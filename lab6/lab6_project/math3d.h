#ifndef MATH3D_H
#define MATH3D_H

#include <cmath>
#include <array>

namespace Math3D
{
constexpr double PI = 3.14159265358979323846;
constexpr double DEG2RAD = PI / 180.0;

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3 &o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3 &o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }

    double length() const { return std::sqrt(x * x + y * y + z * z); }

    Vec3 normalized() const
    {
        double len = length();
        if (len < 1e-12) return {0.0, 0.0, 0.0};
        return {x / len, y / len, z / len};
    }

    static double dot(const Vec3 &a, const Vec3 &b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    static Vec3 cross(const Vec3 &a, const Vec3 &b)
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }
};

struct Vec4
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double w = 1.0;

    Vec3 toVec3() const { return {x, y, z}; }
};

// Матрица 4x4 (хранение [row][col], умножение на вектор-столбец: v' = M * v)
struct Mat4
{
    double m[4][4] = {
        {1, 0, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1}
    };

    static Mat4 identity() { return Mat4{}; }

    static Mat4 translation(double tx, double ty, double tz)
    {
        Mat4 r;
        r.m[0][3] = tx;
        r.m[1][3] = ty;
        r.m[2][3] = tz;
        return r;
    }

    static Mat4 scaling(double sx, double sy, double sz)
    {
        Mat4 r;
        r.m[0][0] = sx;
        r.m[1][1] = sy;
        r.m[2][2] = sz;
        return r;
    }

    static Mat4 rotationX(double deg)
    {
        Mat4 r;
        double a = deg * DEG2RAD;
        double c = std::cos(a), s = std::sin(a);
        r.m[1][1] = c;  r.m[1][2] = -s;
        r.m[2][1] = s;  r.m[2][2] = c;
        return r;
    }

    static Mat4 rotationY(double deg)
    {
        Mat4 r;
        double a = deg * DEG2RAD;
        double c = std::cos(a), s = std::sin(a);
        r.m[0][0] = c;  r.m[0][2] = s;
        r.m[2][0] = -s; r.m[2][2] = c;
        return r;
    }

    static Mat4 rotationZ(double deg)
    {
        Mat4 r;
        double a = deg * DEG2RAD;
        double c = std::cos(a), s = std::sin(a);
        r.m[0][0] = c;  r.m[0][1] = -s;
        r.m[1][0] = s;  r.m[1][1] = c;
        return r;
    }

    // Матрица поворота вокруг произвольной оси P1 -> P2 по формуле Родрига:
    // M = T(P1) * R(u, theta) * T(-P1)
    static Mat4 rotationAroundAxis(const Vec3 &p1, const Vec3 &p2, double deg)
    {
        Vec3 axis = p2 - p1;
        if (axis.length() < 1e-9 || std::abs(deg) < 1e-12)
        {
            return identity();
        }
        Vec3 u = axis.normalized();
        double rad = deg * DEG2RAD;
        double c = std::cos(rad);
        double s = std::sin(rad);
        double t = 1.0 - c;

        Mat4 R;
        R.m[0][0] = t * u.x * u.x + c;
        R.m[0][1] = t * u.x * u.y - s * u.z;
        R.m[0][2] = t * u.x * u.z + s * u.y;

        R.m[1][0] = t * u.x * u.y + s * u.z;
        R.m[1][1] = t * u.y * u.y + c;
        R.m[1][2] = t * u.y * u.z - s * u.x;

        R.m[2][0] = t * u.x * u.z - s * u.y;
        R.m[2][1] = t * u.y * u.z + s * u.x;
        R.m[2][2] = t * u.z * u.z + c;

        return translation(p1.x, p1.y, p1.z) * R * translation(-p1.x, -p1.y, -p1.z);
    }

    // Ручная матрица вида LookAt (правосторонняя система, камера смотрит вдоль -Z)
    static Mat4 lookAt(const Vec3 &eye, const Vec3 &target, const Vec3 &upHint)
    {
        Vec3 f = (target - eye).normalized();
        Vec3 r = Vec3::cross(f, upHint).normalized();
        Vec3 u = Vec3::cross(r, f);

        Mat4 res;
        res.m[0][0] = r.x;  res.m[0][1] = r.y;  res.m[0][2] = r.z;  res.m[0][3] = -Vec3::dot(r, eye);
        res.m[1][0] = u.x;  res.m[1][1] = u.y;  res.m[1][2] = u.z;  res.m[1][3] = -Vec3::dot(u, eye);
        res.m[2][0] = -f.x; res.m[2][1] = -f.y; res.m[2][2] = -f.z; res.m[2][3] =  Vec3::dot(f, eye);
        res.m[3][0] = 0.0;  res.m[3][1] = 0.0;  res.m[3][2] = 0.0;  res.m[3][3] =  1.0;
        return res;
    }

    // Ручная матрица перспективной проекции (NDC z in [-1, 1])
    static Mat4 perspective(double fovDeg, double aspect, double zNear, double zFar)
    {
        Mat4 res;
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                res.m[r][c] = 0.0;

        double tanHalf = std::tan(fovDeg * DEG2RAD * 0.5);
        res.m[0][0] = 1.0 / (aspect * tanHalf);
        res.m[1][1] = 1.0 / tanHalf;
        res.m[2][2] = -(zFar + zNear) / (zFar - zNear);
        res.m[2][3] = -(2.0 * zFar * zNear) / (zFar - zNear);
        res.m[3][2] = -1.0;
        return res;
    }

    Mat4 operator*(const Mat4 &o) const
    {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
        {
            for (int j = 0; j < 4; ++j)
            {
                double sum = 0.0;
                for (int k = 0; k < 4; ++k) sum += m[i][k] * o.m[k][j];
                r.m[i][j] = sum;
            }
        }
        return r;
    }

    Vec4 operator*(const Vec4 &v) const
    {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
            m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
        };
    }

    // Определитель левого верхнего блока 3x3 (знак < 0 означает зеркальное отражение)
    double det3x3() const
    {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
        - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
            + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    }
};
} // namespace Math3D

#endif // MATH3D_H