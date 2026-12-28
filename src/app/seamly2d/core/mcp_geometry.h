// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef SEAMLY_MCP_GEOMETRY_H
#define SEAMLY_MCP_GEOMETRY_H

#include <QJsonObject>

class VContainer;
class VPiece;

namespace McpGeometry
{
/** @brief Return piece measurements and optionally the sampled outlines in pattern units. */
QJsonObject describe(quint32 id, const VPiece &piece, bool include_geometry);

/** @brief Compare two groups of sewing lines using the native curve sampling. */
QJsonObject compare(const VContainer *pattern, const QJsonObject &arguments);
} // namespace McpGeometry
#endif
