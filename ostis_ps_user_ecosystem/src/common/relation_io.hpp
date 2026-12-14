#pragma once

#include <unordered_set>
#include <vector>

#include <sc-memory/sc_agent_context.hpp>
#include <sc-memory/sc_keynodes.hpp>

namespace trust_utils
{
namespace detail
{
class HierarchyKeynodes : public ScKeynodes
{
public:
  static inline ScKeynode const nrel_inclusion{"nrel_inclusion", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_subdividing{"nrel_subdividing", ScType::ConstNodeNonRole};
};
}  // namespace detail

// Проверяет принадлежность элемента классу rootClassAddr напрямую или
// через подклассы по nrel_inclusion / nrel_subdividing. В sc-памяти
// `X <= nrel_inclusion: Y;;` и `Y <= nrel_subdividing: (... -> X ...);;`
// хранятся исходящей дугой Y -> X, поэтому обход идёт вниз от корневого
// класса по исходящим ConstCommonArc, классифицированным этими отношениями.
inline bool IsClassMember(ScAgentContext & context, ScAddr const & nodeAddr, ScAddr const & rootClassAddr)
{
  if (!context.IsElement(nodeAddr) || !context.IsElement(rootClassAddr))
    return false;

  std::unordered_set<ScAddr, ScAddrHashFunc> visited;
  std::vector<ScAddr> frontier{rootClassAddr};
  visited.insert(rootClassAddr);

  while (!frontier.empty())
  {
    ScAddr const currentAddr = frontier.back();
    frontier.pop_back();
    if (currentAddr == nodeAddr || context.CheckConnector(currentAddr, nodeAddr, ScType::ConstPermPosArc))
      return true;

    for (ScKeynode const & relAddr : {detail::HierarchyKeynodes::nrel_inclusion, detail::HierarchyKeynodes::nrel_subdividing})
    {
      ScIterator5Ptr const it5 = context.CreateIterator5(
          currentAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relAddr);
      while (it5->Next())
      {
        if (visited.insert(it5->Get(2)).second)
          frontier.push_back(it5->Get(2));
      }
    }
  }
  return false;
}

// Ищет цель некорневой (не rrel_*) ориентированной бинарной связи
// sourceAddr -[relationAddr]-> ?, представленной как ConstCommonArc,
// классифицированная относительным узлом через ConstPermPosArc --
// стандартный для sc-machine способ хранения нероле-вых бинарных
// отношений (см. ScAction::GetMaxCustomerWaitingTimeLink в sc-machine).
// Возвращает первую найденную цель либо ScAddr::Empty, если связи нет.
inline ScAddr TargetOf(ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

// Создаёт связь sourceAddr -[relationAddr]-> targetAddr в том же
// представлении, которое понимает TargetOf.
inline void LinkByRelation(
    ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & targetAddr, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = context.GenerateConnector(ScType::ConstCommonArc, sourceAddr, targetAddr);
  context.GenerateConnector(ScType::ConstPermPosArc, relationAddr, arcAddr);
}

// Стирает существующую(ие) дугу(и) функционального отношения relationAddr
// от sourceAddr и устанавливает новую цель newTargetAddr через
// LinkByRelation -- для функциональных nrel_* (например,
// nrel_subtask_status), у которых не может быть двух целей одновременно.
inline void SetFunctionalRelationTarget(
    ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & relationAddr, ScAddr const & newTargetAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  while (it5->Next())
    context.EraseElement(it5->Get(1));

  LinkByRelation(context, sourceAddr, newTargetAddr, relationAddr);
}

// Присоединяет targetAddr к sourceAddr (например, коммуникативному акту)
// в роли roleAddr -- стандартное для sc-machine представление ролевых
// (rrel_*) отношений: sourceAddr -[ConstPermPosArc]-> targetAddr,
// классифицированная roleAddr через ConstPermPosArc на саму дугу.
inline void LinkByRole(
    ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & targetAddr, ScAddr const & roleAddr)
{
  ScAddr const arcAddr = context.GenerateConnector(ScType::ConstPermPosArc, sourceAddr, targetAddr);
  context.GenerateConnector(ScType::ConstPermPosArc, roleAddr, arcAddr);
}

// Обходит ВСЕ цели роли roleAddr, присоединённые к sourceAddr в
// представлении LinkByRole (в отличие от TargetOf/LinkByRelation,
// у одной роли из одного источника может быть несколько целей --
// например, rrel_uses_results нескольких результатов на одном
// explanation_construction_act).
template <typename Callback>
inline void ForEachRoleTarget(
    ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & roleAddr, Callback && callback)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
  while (it5->Next())
    callback(it5->Get(2));
}
}  // namespace trust_utils
