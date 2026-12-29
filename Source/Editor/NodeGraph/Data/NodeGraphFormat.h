#pragma once
#include "NodeGraphIdTypes.h"

#include <cstdint>
#include <cinttypes>
#include <type_traits>

//このhファイルはIDのフォーマットのみを管理します

static_assert(std::is_same_v<NodeGraph::NodeId, uint32_t>, "NodeIdの型を変えた場合は、NODEGRAPH_FORMAT_NODEIDの書式も変更してください");
static_assert(std::is_same_v<NodeGraph::LinkId, uint32_t>, "LinkIdの型を変えた場合は、NODEGRAPH_FORMAT_LINKIDの書式も変更してください");
static_assert(std::is_same_v<NodeGraph::NodeTypeId, uint32_t>, "NodeTypeIdの型を変えた場合は、NODEGRAPH_FORMAT_NODETYPEIDの書式も変更してください");
static_assert(std::is_same_v<NodeGraph::AssetId, uint64_t>, "AssetIdの型を変えた場合は、NODEGRAPH_FORMAT_ASSETIDの書式も変更してください");

#define NODEGRAPH_FORMAT_NODEID "%" PRIu32
#define NODEGRAPH_FORMAT_LINKID "%" PRIu32
#define NODEGRAPH_FORMAT_NODETYPEID "%" PRIu32
#define NODEGRAPH_FORMAT_ASSETID "%" PRIu64