#pragma once

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <sc-memory/sc_agent_context.hpp>

#include "keynodes/similarity_keynodes.hpp"

namespace trust_utils
{
// Обход вверх от classAddr к родителям по nrel_inclusion (включая сам classAddr).
// В sc-памяти утверждение `X <= nrel_inclusion: Y;;` хранится как входящая
// в X дуга Y -[ConstCommonArc, nrel_inclusion]-> X (тот же формат, что
// читает ScAgentBuilder::ResolveAbstractAgent), поэтому родители ищутся
// по ВХОДЯЩИМ ConstCommonArc, классифицированным nrel_inclusion.
// nrel_inclusion транзитивно по аксиоме, но в графе дуги транзитивного
// замыкания не материализованы, поэтому обход выполняется явно.
// Глубина -- длина кратчайшего пути до rootAddr + 1 (depth(rootAddr) = 1),
// что сохраняет корректность меры при ромбовидном наследовании.
// Если rootAddr недостижим, classAddr не принадлежит таксономии rootAddr.
inline std::unordered_map<ScAddr, size_t, ScAddrHashFunc> CollectTaxonomyDepths(
    ScAgentContext & context, ScAddr const & classAddr, ScAddr const & rootAddr)
{
  std::unordered_map<ScAddr, size_t, ScAddrHashFunc> distances;
  std::queue<ScAddr> frontier;
  distances.emplace(classAddr, 0);
  frontier.push(classAddr);

  while (!frontier.empty())
  {
    ScAddr const currentAddr = frontier.front();
    frontier.pop();
    size_t const nextDistance = distances[currentAddr] + 1;

    ScIterator5Ptr const it5 = context.CreateIterator5(
        ScType::Unknown,
        ScType::ConstCommonArc,
        currentAddr,
        ScType::ConstPermPosArc,
        SimilarityKeynodes::nrel_inclusion);
    while (it5->Next())
    {
      ScAddr const superAddr = it5->Get(0);
      if (distances.emplace(superAddr, nextDistance).second)
        frontier.push(superAddr);
    }
  }

  auto const rootIt = distances.find(rootAddr);
  if (rootIt == distances.end())
    return {};

  size_t const rootDistance = rootIt->second;
  std::unordered_map<ScAddr, size_t, ScAddrHashFunc> depths;
  for (auto const & [nodeAddr, distance] : distances)
  {
    if (distance <= rootDistance)
      depths.emplace(nodeAddr, rootDistance - distance + 1);
  }
  return depths;
}

// Определяет типы задачи τ для экземпляра подзадачи или возвращает сам
// classAddr, если он уже является классом внутри таксономии rootAddr.
inline std::vector<ScAddr> ResolveTaskTypes(
    ScAgentContext & context, ScAddr const & taskOrSubtask, ScAddr const & rootAddr)
{
  if (!CollectTaxonomyDepths(context, taskOrSubtask, rootAddr).empty())
    return {taskOrSubtask};

  std::vector<ScAddr> types;
  ScIterator3Ptr const it3 =
      context.CreateIterator3(ScType::NodeConstClass, ScType::ConstPermPosArc, taskOrSubtask);
  while (it3->Next())
  {
    ScAddr const candidateAddr = it3->Get(0);
    if (!CollectTaxonomyDepths(context, candidateAddr, rootAddr).empty())
      types.push_back(candidateAddr);
  }
  return types;
}

// Парная мера Ву—Палмера: 2·depth(lcs(τ_σ, τ_s)) / (depth(τ_σ) + depth(τ_s)).
// Возвращает -1.0, если хотя бы один тип не принадлежит таксономии rootAddr.
inline double ComputePairTypeSimilarity(
    ScAgentContext & context, ScAddr const & tauSigma, ScAddr const & tauS, ScAddr const & rootAddr)
{
  auto const depthsSigma = CollectTaxonomyDepths(context, tauSigma, rootAddr);
  auto const depthsS = CollectTaxonomyDepths(context, tauS, rootAddr);
  if (depthsSigma.empty() || depthsS.empty())
    return -1.0;

  // В дереве глубина общего предка одна и та же с обеих сторон; в DAG
  // берётся min(d_sigma, d_s) общего предка, что выбирает ближайший
  // общий надкласс и гарантирует depth(lcs) <= min(depth(τ_σ), depth(τ_s)),
  // то есть sim_T <= 1 даже при множественном наследовании и циклах.
  size_t lcsDepth = 0;
  for (auto const & [ancestorAddr, depthSigma] : depthsSigma)
  {
    auto const it = depthsS.find(ancestorAddr);
    if (it != depthsS.end())
      lcsDepth = std::max(lcsDepth, std::min(depthSigma, it->second));
  }

  return 2.0 * static_cast<double>(lcsDepth) /
         static_cast<double>(depthsSigma.at(tauSigma) + depthsS.at(tauS));
}
}  // namespace trust_utils
