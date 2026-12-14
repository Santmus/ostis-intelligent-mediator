#pragma once

#include <cmath>
#include <string>

#include <sc-memory/sc_agent_context.hpp>

namespace trust_utils
{
// SetLinkContent(addr, float) сериализует сырые байты значения
// (ScStreamMakeReadT), тогда как шаблонный GetLinkContent всегда
// читает содержимое через текстовый istringstream — несовместимая
// пара для числовых типов. Поэтому числовые значения хранятся как
// строки явно, используя проверенный в тестах sc-memory путь
// (SetLinkContent/GetLinkContent со строкой).
// Разбор строгий: вся строка (кроме хвостовых пробельных символов)
// обязана быть конечным числом — std::stof без проверки хвоста парсил
// бы "0.5abc" или ISO-дату как число, а "nan"/"inf" без исключения.
inline bool ReadFloatLinkContent(ScAgentContext & context, ScAddr const & linkAddr, float & outValue)
{
  std::string content;
  if (!context.GetLinkContent(linkAddr, content))
    return false;

  size_t pos = 0;
  float parsed = 0.0f;
  try
  {
    parsed = std::stof(content, &pos);
  }
  catch (std::exception const &)
  {
    return false;
  }

  if (content.find_first_not_of(" \t\r\n", pos) != std::string::npos || !std::isfinite(parsed))
    return false;

  outValue = parsed;
  return true;
}

inline void WriteFloatLinkContent(ScAgentContext & context, ScAddr const & linkAddr, float value)
{
  context.SetLinkContent(linkAddr, std::to_string(value));
}

inline bool IsUnitInterval(float value)
{
  return value >= 0.0f && value <= 1.0f;
}
}  // namespace trust_utils
