#include "math.hpp"
#include <cstddef>
#include <cmath>

Mat4	identityMatrix() {
	Mat4	matrix{};

	matrix.pos(0, 0) = 1.0f;
	matrix.pos(1, 1) = 1.0f;
	matrix.pos(2, 2) = 1.0f;
	matrix.pos(3, 3) = 1.0f;

	return (matrix);
}

Mat4	multiplyMatrix(Mat4 const & one, Mat4 const & other) {
	Mat4	matrix{};

	for (size_t i = 0; i < 4; ++i) {
		for (size_t j = 0; j < 4; ++j) {
			for (size_t k = 0; k < 4; ++k) {
				matrix.pos(j, i) += one.pos(k,i) * other.pos(j, k);
			}
		}
	}

	return (matrix);
}

Mat4	translationMatrix(float x, float y, float z) {
	Mat4	matrix = identityMatrix();

	matrix.pos(3, 0) = x;
	matrix.pos(3, 1) = y;
	matrix.pos(3, 2) = z;

	return (matrix);
}

Mat4	scalingMatrix(float x, float y, float z) {
	Mat4	matrix{};

	matrix.pos(0, 0) = x;
	matrix.pos(1, 1) = y;
	matrix.pos(2, 2) = z;
	matrix.pos(3, 3) = 1.0f;

	return (matrix);
}

Mat4	rotationXMatrix(float angle) {
	Mat4	matrix{};
	
	matrix.pos(0, 0) = 1.0f;
	matrix.pos(1, 1) = std::cos(angle);
	matrix.pos(2, 1) = -std::sin(angle);
	matrix.pos(1, 2) = std::sin(angle);
	matrix.pos(2, 2) = std::cos(angle);
	matrix.pos(3, 3) = 1.0f;

	return (matrix);
}

Mat4	rotationYMatrix(float angle) {
	Mat4	matrix{};
	
	matrix.pos(0, 0) = std::cos(angle);
	matrix.pos(2, 0) = std::sin(angle);
	matrix.pos(1, 1) = 1.0f;
	matrix.pos(0, 2) = -std::sin(angle);
	matrix.pos(2, 2) = std::cos(angle);
	matrix.pos(3, 3) = 1.0f;

	return (matrix);
}

Mat4	rotationZMatrix(float angle) {
	Mat4	matrix{};

	matrix.pos(0, 0) = std::cos(angle);
	matrix.pos(1, 0) = -std::sin(angle);
	matrix.pos(0, 1) = std::sin(angle);
	matrix.pos(1, 1) = std::cos(angle);
	matrix.pos(2, 2) = 1.0f;
	matrix.pos(3, 3) = 1.0f;

	return (matrix);
}

Mat4	modelMatrix(float tx, float ty, float tz, float rx, float ry, float rz, float sx, float sy, float sz) {
	Mat4	matrix{};

	matrix = multiplyMatrix(rotationXMatrix(rx), scalingMatrix(sx, sy, sz));
	matrix = multiplyMatrix(rotationYMatrix(ry), matrix);
	matrix = multiplyMatrix(rotationZMatrix(rz), matrix);
	matrix = multiplyMatrix(translationMatrix(tx, ty, tz), matrix);

	return (matrix);
}

Mat4	viewMatrix(float tx, float ty, float tz, float rx, float ry, float rz) {
	Mat4	matrix{};

	matrix = multiplyMatrix(rotationZMatrix(-rz), translationMatrix(-tx, -ty, -tz));
	matrix = multiplyMatrix(rotationYMatrix(-ry), matrix);
	matrix = multiplyMatrix(rotationXMatrix(-rx), matrix);

	return (matrix);
}

Mat4	projectionMatrix(float fov, float aspect, float near, float far) {
	Mat4	matrix{};

	float halfHeight = std::tan(fov / 2);
	float halfWidth = halfHeight * aspect;
	matrix.pos(0, 0) = 1.0f / halfWidth;
	matrix.pos(1, 1) = -1.0f / halfHeight;
	matrix.pos(2, 2) = far / (near - far);
	matrix.pos(3, 2) = (near * far) / (near - far);
	matrix.pos(2, 3) = -1;

	return (matrix);
}