#include "frame/plane.hpp"

#include <Eigen/LU>
#include <Eigen/SVD>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace gompeicv::solver {
namespace {

constexpr double kMaxDistance = 0.01;  // metres

}  // namespace

PointsFrame frameOf(const std::span<const Eigen::Vector3d> points) {
  Eigen::Matrix3Xd offsets(3, static_cast<Eigen::Index>(points.size()));
  for (std::size_t i = 0; i < points.size(); ++i) {
    offsets.col(static_cast<Eigen::Index>(i)) = points[i];
  }
  const Eigen::Vector3d middle = offsets.rowwise().mean();
  offsets.colwise() -= middle;

  // The directions the points spread in, widest first.
  const Eigen::JacobiSVD<Eigen::Matrix3Xd> svd(offsets, Eigen::ComputeFullU);
  const Eigen::Vector3d x = svd.matrixU().col(0);
  const Eigen::Vector3d y = svd.matrixU().col(1);
  // Not the third direction, which could make a mirror instead of a rotation.
  const Eigen::Vector3d z = x.cross(y);

  PointsFrame frame;
  frame.fieldFromPoints.linear() << x, y, z;
  frame.fieldFromPoints.translation() = middle;
  frame.coplanar = (z.transpose() * offsets).cwiseAbs().maxCoeff() <= kMaxDistance;
  return frame;
}

Eigen::Isometry3d turnedForIppe(Eigen::Isometry3d fieldFromPlane,
                                const std::span<const Eigen::Vector3d> points,
                                const std::span<const Eigen::Vector2d> directions) {
  constexpr double kExtraTurn = 0.5;  // radians

  // The 2x2 matrix that best turns places on the plane into places in the image.
  Eigen::Vector2d middle = Eigen::Vector2d::Zero();
  for (const Eigen::Vector2d& direction : directions) {
    middle += direction / static_cast<double>(directions.size());
  }
  const Eigen::Isometry3d planeFromField = fieldFromPlane.inverse();
  Eigen::Matrix2d planeSquared = Eigen::Matrix2d::Zero();
  Eigen::Matrix2d imageTimesPlane = Eigen::Matrix2d::Zero();
  for (std::size_t i = 0; i < points.size(); ++i) {
    const Eigen::Vector2d onPlane = (planeFromField * points[i]).head<2>();
    planeSquared += onPlane * onPlane.transpose();
    imageTimesPlane += (directions[i] - middle) * onPlane.transpose();
  }
  Eigen::Matrix2d imageFromPlane = imageTimesPlane * planeSquared.inverse();

  // A mirror means that z points towards the camera.
  if (imageFromPlane.determinant() < 0) {
    fieldFromPlane.rotate(Eigen::AngleAxisd(std::numbers::pi, Eigen::Vector3d::UnitX()));
    imageFromPlane.col(1) *= -1;
  }
  const double turn = std::atan2(imageFromPlane(1, 0) - imageFromPlane(0, 1),
                                 imageFromPlane(0, 0) + imageFromPlane(1, 1));
  fieldFromPlane.rotate(Eigen::AngleAxisd(kExtraTurn - turn, Eigen::Vector3d::UnitZ()));
  return fieldFromPlane;
}

}  // namespace gompeicv::solver
