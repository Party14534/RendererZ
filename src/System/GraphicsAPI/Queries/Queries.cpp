#include "Queries.h"
#include "types.h"

APIQuery::APIQuery(QueryType type, shared<GraphicsAPI> api) :
    type(type),
    writeId(0),
    readId(1)
{
    queries = api->generateQueries();
}

void APIQuery::beginQuery(shared<GraphicsAPI> api) {
    api->beginQuery(type, queries[writeId]);
}

void APIQuery::endQuery(shared<GraphicsAPI> api) {
    api->endQuery(type);

    std::swap(writeId, readId);
}

u64 APIQuery::getResult(shared<GraphicsAPI> api) {
    return api->getQueryResult(queries[readId]);
}
