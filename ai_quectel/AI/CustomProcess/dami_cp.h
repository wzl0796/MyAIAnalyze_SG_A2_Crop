#ifndef _H_DAMI_CP
#define _H_DAMI_CP
#include "AI.h"

namespace CP {
namespace DaMi {

void quanLsRateFilter(std::unordered_map<std::string, std::vector<std::string>>& mapConfig, std::vector<BBox>& vecBoxes);
    
} // namespace DAMI
} // namespace CP



#endif