#include "agent_execution_monitor.hpp"

#include <cmath>
#include <string>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/lifecycle_keynodes.hpp"

using trust_utils::ReadFloatLinkContent;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
bool ReadResource(ScAgentContext & context, ScAddr const & stateAddr, ScAddr const & relationAddr, float & outValue)
{
  ScAddr const linkAddr = TargetOf(context, stateAddr, relationAddr);
  return context.IsElement(linkAddr) && ReadFloatLinkContent(context, linkAddr, outValue)
         && std::isfinite(outValue) && outValue >= 0.0f && std::floor(outValue) == outValue;
}

bool IsWorkingState(ScAgentContext & context, ScAddr const & stateAddr)
{
  if (context.CheckConnector(LifecycleKeynodes::concept_working_state, stateAddr, ScType::ConstPermPosArc))
    return true;

  ScIterator3Ptr const classesIt =
      context.CreateIterator3(ScType::NodeConstClass, ScType::ConstPermPosArc, stateAddr);
  while (classesIt->Next())
  {
    ScIterator5Ptr const subIt = context.CreateIterator5(
        LifecycleKeynodes::concept_working_state, ScType::ConstCommonArc, classesIt->Get(0),
        ScType::ConstPermPosArc, LifecycleKeynodes::nrel_subdividing);
    if (subIt->Next())
      return true;
  }
  return false;
}

bool IsIsoUtcStamp(std::string const & text)
{
  if (text.size() != 20 || text[10] != 'T' || text[19] != 'Z' || text[4] != '-' || text[7] != '-'
      || text[13] != ':' || text[16] != ':')
    return false;
  for (size_t i = 0; i < text.size(); ++i)
  {
    if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16 || i == 19)
      continue;
    if (text[i] < '0' || text[i] > '9')
      return false;
  }
  return true;
}

bool ReadTimestamp(ScAgentContext & context, ScAddr const & linkAddr, float & numValue, std::string & textValue)
{
  std::string content;
  if (context.GetLinkContent(linkAddr, content))
  {
    size_t pos = 0;
    try
    {
      float const parsed = std::stof(content, &pos);
      if (content.find_first_not_of(" \t\r\n", pos) == std::string::npos && std::isfinite(parsed))
      {
        numValue = parsed;
        textValue.clear();
        return true;
      }
    }
    catch (std::exception const &)
    {
    }
  }

  if (!context.GetLinkContent(linkAddr, textValue) || !IsIsoUtcStamp(textValue))
    return false;
  numValue = 0.0f;
  return true;
}
}  // namespace

ScAddr AgentExecutionMonitor::GetActionClass() const
{
  return LifecycleKeynodes::action_monitor_request_resources;
}

ScResult AgentExecutionMonitor::DoProgram(ScAction & action)
{
  auto const & [requestAddr, deadlineLinkAddr, nowLinkAddr, resultLevelAddr] = action.GetArguments<4>();
  if (!m_context.IsElement(requestAddr) || !m_context.IsElement(deadlineLinkAddr)
      || !m_context.IsElement(nowLinkAddr) || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentExecutionMonitor: action does not have all four arguments.");
    return action.FinishWithError();
  }

  float deadlineNum = 0.0f;
  float nowNum = 0.0f;
  std::string deadlineText;
  std::string nowText;
  if (!ReadTimestamp(m_context, deadlineLinkAddr, deadlineNum, deadlineText)
      || !ReadTimestamp(m_context, nowLinkAddr, nowNum, nowText)
      || deadlineText.empty() != nowText.empty())
  {
    m_logger.Error("AgentExecutionMonitor: deadline and now must share one numeric or ISO-8601 UTC format.");
    return action.FinishWithError();
  }
  bool const timedOut = !nowText.empty() ? (nowText > deadlineText) : (nowNum > deadlineNum);

  ScAddr const stateAddr = TargetOf(m_context, requestAddr, LifecycleKeynodes::nrel_has_state);
  float bRem = 0.0f;
  float dRem = 0.0f;
  bool const working = m_context.IsElement(stateAddr) && IsWorkingState(m_context, stateAddr)
                       && ReadResource(m_context, stateAddr, LifecycleKeynodes::nrel_remaining_reassignment_budget, bRem)
                       && ReadResource(m_context, stateAddr, LifecycleKeynodes::nrel_remaining_replanning_depth, dRem);

  ScAddr eventClassAddr;
  if (timedOut)
    eventClassAddr = LifecycleKeynodes::concept_event_timeout;
  else if (working && bRem == 0.0f && dRem == 0.0f)
    eventClassAddr = LifecycleKeynodes::concept_event_depth_exhausted;
  else if (working && bRem == 0.0f && dRem > 0.0f)
    eventClassAddr = LifecycleKeynodes::concept_event_budget_exhausted;

  ScAddr valueLinkAddr;
  ScIterator3Ptr const it3 =
      m_context.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  if (it3->Next())
    valueLinkAddr = it3->Get(2);
  else
  {
    valueLinkAddr = m_context.GenerateLink(ScType::ConstNodeLink);
    m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, valueLinkAddr);
  }
  WriteFloatLinkContent(m_context, valueLinkAddr, eventClassAddr.IsValid() ? 1.0f : 0.0f);

  ScAddr eventAddr;
  if (eventClassAddr.IsValid())
  {
    eventAddr = m_context.GenerateNode(ScType::ConstNode);
    m_context.GenerateConnector(ScType::ConstPermPosArc, LifecycleKeynodes::concept_transition_event, eventAddr);
    m_context.GenerateConnector(ScType::ConstPermPosArc, eventClassAddr, eventAddr);
    m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, eventAddr);
  }

  action.FormResult(eventAddr, valueLinkAddr);
  m_logger.Debug("AgentExecutionMonitor: timeout = ", timedOut, ", working = ", working);
  return action.FinishSuccessfully();
}
