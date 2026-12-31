#include "support/board_corners.hpp"

#include <gtest/gtest.h>

#include <Eigen/Dense>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <random>

#include "support/value_of.hpp"

namespace gompeicv::lens {
namespace {

bool isInside(const Eigen::Vector2d& pixel, const ImageSize size) {
  // Whole numbers are pixel centers, so the picture reaches half a pixel past them.
  return pixel.x() >= -0.5 && pixel.x() <= size.width - 0.5 && pixel.y() >= -0.5 &&
         pixel.y() <= size.height - 0.5;
}

// Columns by rows pixels, from one edge of the picture to the other. margin is the part of
// the picture left out at each edge.
std::vector<Eigen::Vector2d> pixelGrid(const int columns, const int rows, const ImageSize size,
                                       const double margin) {
  std::vector<Eigen::Vector2d> pixels;
  for (int row = 0; row < rows; ++row) {
    for (int column = 0; column < columns; ++column) {
      const double across = margin + (1 - 2 * margin) * column / (columns - 1);
      const double down = margin + (1 - 2 * margin) * row / (rows - 1);
      pixels.emplace_back(across * (size.width - 1), down * (size.height - 1));
    }
  }
  return pixels;
}

Eigen::Vector3d inCamera(const BoardPose& pose, const Eigen::Vector3d& point) {
  const double angle = pose.rotation.norm();
  return Eigen::AngleAxisd(angle, pose.rotation.normalized()) * point + pose.translation;
}

// Whether the pixel's direction is the point's. Far outside the picture, a distortion model
// can fold back and put a point inside it, where no real camera would see it.
bool comesFrom(const Intrinsics& intrinsics, const Eigen::Vector2d& pixel,
               const Eigen::Vector3d& point) {
  const auto direction = unproject(intrinsics, std::vector{pixel}).front();
  return direction.has_value() && (*direction - point / point.z()).norm() < 1e-4;
}

}  // namespace

std::vector<Eigen::Vector3d> boardCorners() {
  std::vector<Eigen::Vector3d> corners;
  for (int row = 0; row < 8; ++row) {
    for (int column = 0; column < 12; ++column) {
      corners.emplace_back(0.03 * (column - 5.5), 0.03 * (row - 3.5), 0.0);
    }
  }
  return corners;
}

std::vector<BoardPose> tiltedPoses(const Intrinsics& intrinsics, const ImageSize size) {
  constexpr std::array<double, 3> kDistances{0.45, 0.6, 0.8};
  constexpr std::array<double, 4> kTilts{0.35, 0.6, 0.45, 0.7};
  const auto directions = unproject(intrinsics, pixelGrid(5, 4, size, 0.15));

  std::vector<BoardPose> poses;
  for (std::size_t i = 0; i < directions.size(); ++i) {
    // The golden angle, so that no two tilts are the same way.
    const double way = static_cast<double>(i) * std::numbers::pi * (3 - std::sqrt(5.0));
    BoardPose pose;
    pose.rotation =
        kTilts.at(i % kTilts.size()) * Eigen::Vector3d(std::cos(way), std::sin(way), 0.0);
    pose.translation = kDistances.at(i % kDistances.size()) * valueOf(directions[i]).normalized();
    poses.push_back(pose);
  }
  return poses;
}

std::vector<BoardPose> faceOnPoses() {
  std::vector<BoardPose> poses;
  for (int i = 0; i < 12; ++i) {
    BoardPose pose;
    pose.rotation = {0.0, 0.0, 0.1 * (i % 5 - 2)};
    pose.translation = {0.08 * (i % 3 - 1), 0.05 * (i % 4 - 1.5), 0.5 + 0.04 * i};
    poses.push_back(pose);
  }
  return poses;
}

std::vector<BoardView> viewsOf(const Intrinsics& intrinsics, const std::span<const BoardPose> poses,
                               const ImageSize size) {
  const std::vector<Eigen::Vector3d> corners = boardCorners();
  std::vector<BoardView> views;
  for (const BoardPose& pose : poses) {
    const auto pixels = project(intrinsics, pose, corners);
    BoardView view;
    for (std::size_t i = 0; i < corners.size(); ++i) {
      const std::optional<Eigen::Vector2d>& pixel = pixels[i];
      if (pixel.has_value() && isInside(*pixel, size) &&
          comesFrom(intrinsics, *pixel, inCamera(pose, corners[i]))) {
        view.points.push_back(corners[i]);
        view.pixels.push_back(*pixel);
      }
    }
    views.push_back(view);
  }
  return views;
}

void addNoise(std::vector<BoardView>& views, const double sigma, const std::uint32_t seed) {
  // std::normal_distribution gives different numbers with different standard libraries, so
  // this is the Box-Muller transform.
  std::mt19937 random(seed);
  const auto uniform = [&random] { return (static_cast<double>(random()) + 0.5) / 4294967296.0; };
  for (BoardView& view : views) {
    for (Eigen::Vector2d& pixel : view.pixels) {
      const double radius = sigma * std::sqrt(-2 * std::log(uniform()));
      const double angle = 2 * std::numbers::pi * uniform();
      pixel += radius * Eigen::Vector2d(std::cos(angle), std::sin(angle));
    }
  }
}

double mappingError(const Intrinsics& truth, const Intrinsics& estimate, const ImageSize size) {
  const std::vector<Eigen::Vector2d> pixels = pixelGrid(17, 11, size, 0.0);
  std::vector<Eigen::Vector3d> directions;
  for (const auto& direction : unproject(truth, pixels)) {
    directions.push_back(valueOf(direction));
  }

  const auto count = static_cast<Eigen::Index>(pixels.size());
  const int rotationColumn = intrinsicCount(estimate);
  BoardPose turn;
  Eigen::VectorXd errors(2 * count);
  // Gauss-Newton on the rotation. It's small, so a few steps settle it.
  for (int step = 0; step < 10; ++step) {
    const ProjectionWithJacobian projection = projectWithJacobian(estimate, turn, directions);
    for (Eigen::Index i = 0; i < count; ++i) {
      const auto point = static_cast<std::size_t>(i);
      errors.segment<2>(2 * i) = valueOf(projection.pixels[point]) - pixels[point];
    }
    const Eigen::MatrixXd jacobian = projection.jacobian.middleCols(rotationColumn, 3);
    turn.rotation -= jacobian.colPivHouseholderQr().solve(errors);
  }
  return std::sqrt(errors.squaredNorm() / static_cast<double>(count));
}

}  // namespace gompeicv::lens
