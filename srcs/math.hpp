#ifndef MATH_HPP
# define MATH_HPP

struct	Mat4 {
	float			values[16] = {};

	float &			pos(int column, int row) {
		return (values[(column * 4) + row]);
	}

	float const &	pos(int column, int row) const {
		return (values[(column * 4) + row]);
	}
};

Mat4	identityMatrix();
Mat4	multiplyMatrix(Mat4 const & one, Mat4 const & other);
Mat4	translationMatrix(float x, float y, float z);
Mat4	scalingMatrix(float x, float y, float z);
Mat4	rotationXMatrix(float angle);
Mat4	rotationYMatrix(float angle);
Mat4	rotationZMatrix(float angle);
Mat4	modelMatrix(
	float tx, float ty, float tz,
	float rx, float ry, float rz,
	float sx, float sy, float sz
);
Mat4	viewMatrix(
	float tx, float ty, float tz,
	float rx, float ry, float rz
);
Mat4	projectionMatrix(float fov, float aspect, float near, float far);
#endif