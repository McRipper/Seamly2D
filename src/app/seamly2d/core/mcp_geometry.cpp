// SPDX-License-Identifier: GPL-3.0-or-later
#include "mcp_geometry.h"
#include "application_2d.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../vpatterndb/variables/custom_variable.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vpatterndb/vpiecepath.h"
#include "../vtools/tools/vabstracttool.h"
#include <QJsonArray>
#include <QLineF>
#include <QPolygonF>
#include <cmath>
#include <stdexcept>

namespace
{
// Modeling nodes can belong to a different block. Resolve them in the piece's
// own container and provide the same width variable as the native piece tool.
VContainer pieceData(quint32 id, const VPiece &piece)
{
    auto data = VAbstractPattern::getTool(id)->getData();
    data.AddVariable(currentSeamAllowance, new CustomVariable(&data, currentSeamAllowance, 0, piece.GetSAWidth(),
                                                              QString::number(piece.GetSAWidth(), 'g', 17), true));
    return data;
}

QJsonArray coordinates(const QVector<QPointF> &points)
{
    if (points.size() > 10000)
    {
        throw std::runtime_error("Path exceeds the 10000 point read limit.");
    }
    QJsonArray result;
    for (const auto &point : points)
    {
        result.append(QJsonObject{{"x", qApp->fromPixel(point.x())}, {"y", qApp->fromPixel(point.y())}});
    }
    return result;
}

QJsonObject outline(const QVector<QPointF> &points, bool include_geometry)
{
    qreal area = 0;
    for (int i = 0; i < points.size(); ++i)
    {
        const auto a = points.at(i), b = points.at((i + 1) % points.size());
        area += a.x() * b.y() - b.x() * a.y();
    }
    if (!std::isfinite(area))
    {
        throw std::runtime_error("Non-finite outline coordinates.");
    }
    const auto bounds = QPolygonF(points).boundingRect();
    const auto factor = qApp->fromPixel(1);
    QJsonObject result{{"area", std::abs(area) * factor * factor / 2},
                       {"bounds", QJsonObject{{"x", qApp->fromPixel(bounds.x())},
                                              {"y", qApp->fromPixel(bounds.y())},
                                              {"width", qApp->fromPixel(bounds.width())},
                                              {"height", qApp->fromPixel(bounds.height())}}}};
    if (include_geometry)
    {
        result.insert("points", coordinates(points));
    }
    return result;
}

QVector<QPointF> internalPoints(const VPiece &piece, const VContainer &data, const VPiecePath &path)
{
    if (path.extendStartPoint() || path.extendEndPoint())
    {
        return path.PathPoints(&data, piece.cutPathPoints(&data));
    }
    return path.PathPoints(&data);
}

qreal openLength(const QVector<QPointF> &points)
{
    qreal length = 0;
    for (int i = 1; i < points.size(); ++i)
    {
        length += QLineF(points.at(i - 1), points.at(i)).length();
    }
    return length;
}

qreal segmentLength(const VPiece &piece, const VContainer &data, const QJsonObject &segment)
{
    const bool from = segment.contains("from_node_id"), to = segment.contains("to_node_id");
    if (from != to || (from && segment.contains("path_id")))
    {
        throw std::runtime_error("Specify an internal path or a pair of boundary node IDs.");
    }
    if (segment.contains("path_id"))
    {
        const auto path_id = static_cast<quint32>(segment.value("path_id").toInt());
        if (!piece.getInternalPaths().contains(path_id))
        {
            throw std::runtime_error("Internal path does not belong to this piece.");
        }
        return openLength(internalPoints(piece, data, data.getPiecePath(path_id)));
    }
    if (piece.hasSeamAllowance() && piece.hasSeamAllowanceBuiltIn())
    {
        throw std::runtime_error("Built-in allowance: specify an explicit internal sewing line.");
    }
    if (!from)
    {
        return piece.seamlineLength(&data);
    }
    const auto boundary = piece.GetPath();
    const auto index = [&](const QString &key)
    {
        const int i = boundary.indexOfNode(static_cast<quint32>(segment.value(key).toInt()));
        if (i < 0 || boundary.at(i).isExcluded() || boundary.at(i).GetTypeTool() != Tool::NodePoint)
        {
            throw std::runtime_error("Endpoints must be included point nodes on this piece.");
        }
        return i;
    };
    const int first = index("from_node_id"), last = index("to_node_id");
    if (first == last)
    {
        throw std::runtime_error("Choose distinct endpoints or omit both for the full perimeter.");
    }
    VPiecePath span(PiecePathType::InternalPath);
    for (int i = first; i != last; i = (i + 1) % boundary.nodeCount())
    {
        span.Append(boundary.at(i));
    }
    span.Append(boundary.at(last));
    return openLength(span.PathPoints(&data));
}
} // namespace

QJsonObject McpGeometry::describe(quint32 id, const VPiece &piece, bool include_geometry)
{
    const auto data = pieceData(id, piece);
    QJsonArray paths;
    for (const auto path_id : piece.getInternalPaths())
    {
        const auto path = data.getPiecePath(path_id);
        const auto points = internalPoints(piece, data, path);
        const auto length = qApp->fromPixel(openLength(points));
        if (!std::isfinite(length))
        {
            throw std::runtime_error("Non-finite internal path length.");
        }
        QJsonObject row{{"path_id", static_cast<double>(path_id)}, {"name", path.getName()}, {"length", length}};
        if (include_geometry)
        {
            row.insert("points", coordinates(points));
        }
        paths.append(row);
    }
    return {{"main_path", outline(piece.mainPathPoints(&data), include_geometry)},
            {"seam_allowance_path", outline(piece.seamAllowancePoints(&data), include_geometry)},
            {"internal_paths", paths}};
}

QJsonObject McpGeometry::compare(const VContainer *pattern, const QJsonObject &arguments)
{
    const auto sideLength = [&](const QJsonArray &segments)
    {
        if (segments.isEmpty() || segments.size() > 64)
        {
            throw std::runtime_error("Each side must contain between 1 and 64 segments.");
        }
        qreal total = 0;
        for (const auto &entry : segments)
        {
            const auto segment = entry.toObject();
            const auto id = static_cast<quint32>(segment.value("piece_id").toInt());
            if (!pattern->DataPieces()->contains(id))
            {
                throw std::runtime_error("Unknown piece ID.");
            }
            const auto piece = pattern->DataPieces()->value(id);
            const auto length = segmentLength(piece, pieceData(id, piece), segment);
            if (!std::isfinite(length) || length <= 0)
            {
                throw std::runtime_error("Expected a finite sewing line of positive length.");
            }
            total += length;
        }
        return qApp->fromPixel(total);
    };
    const auto tolerance = arguments.value("tolerance").toDouble(-1);
    if (tolerance < 0 || !std::isfinite(tolerance))
    {
        throw std::runtime_error("Expected a non-negative tolerance in pattern units.");
    }
    const auto left = sideLength(arguments.value("left").toArray());
    const auto right = sideLength(arguments.value("right").toArray());
    const auto delta = left - right;
    return {{"left_length", left},    {"right_length", right},
            {"delta", delta},         {"absolute_difference", std::abs(delta)},
            {"tolerance", tolerance}, {"matches", std::abs(delta) <= tolerance || qFuzzyCompare(left, right)}};
}
