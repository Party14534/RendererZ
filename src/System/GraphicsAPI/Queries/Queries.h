#ifndef QUERIES_H
#define QUERIES_H

#include <vector>

#include "Math/math.h"
#include "types.h"
#include "System/GraphicsAPI/GraphicsAPI.h"

// Double-Buffered API Query
struct APIQuery {
    std::vector<u32> queries;

    QueryType type;
    u32 writeId, readId;
    bool isFirstFrame = true;

    APIQuery(QueryType type, shared<GraphicsAPI> api);

    void beginQuery(shared<GraphicsAPI> api);
    void endQuery(shared<GraphicsAPI> api);
    u64 getResult(shared<GraphicsAPI> api);
};

#endif
