#include "my_tree.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "my_log.h"
#include <algorithm>
#include <set>  

static node_t* add_node_by_root(my_tree_t* tree, node_t* curr_node, tree_val_t data_to_add);

node_t* new_node(my_tree_t* tree, tree_val_t data)
{
    assert(tree);

    node_t* node = new node_t;
    node->data   = data;

    return node;
}

err_code_t tree_ctor(my_tree_t* tree)
{
    assert(tree);
    tree->size = 0;
    tree->root = NULL;
    tree->all_nodes.clear();
    tree->id_to_node.clear();

    return OK;
}

err_code_t tree_dtor(my_tree_t* tree)
{
    CHECK_TREE(tree);

    if (!tree) return ERROR_TREE_IS_NULL;
    
    for (size_t i = 0; i < tree->all_nodes.size(); i++)
    {
        delete tree->all_nodes[i];
    }
    
    tree->all_nodes.clear();
    tree->id_to_node.clear();
    tree->size = 0;
    tree->root = NULL;
    
    return OK;
}

err_code_t add_node(my_tree_t *tree, tree_val_t data_to_add)
{
    CHECK_TREE(tree);
    
    if (tree->id_to_node.find(data_to_add) != tree->id_to_node.end())
    {
        printf("[WARN] Node with data=%d already exists\n", data_to_add);
        return OK;
    }
    
    node_t* new_n = new_node(tree, data_to_add);
    tree->id_to_node[data_to_add] = new_n;
    tree->all_nodes.push_back(new_n);
    tree->size++;
    
    if (tree->root == NULL)
    {
        tree->root = new_n;
    }
    
    TREE_DUMP(tree, new_n, "Added node with data=%d", data_to_add);

    return OK;
}

err_code_t print_tree(my_tree_t* tree)
{
    CHECK_TREE(tree);

    printf("Graph with %zu nodes:\n", tree->size);
    for (size_t i = 0; i < tree->all_nodes.size(); i++)
    {
        print_node(tree->all_nodes[i]);
    }
    return OK;
}

err_code_t print_node(node_t* node)
{
    if (!node) return ERROR_TREE_IS_NULL;
    
    printf("Node %d -> ", node->data);
    for (size_t i = 0; i < node->successors.size(); i++)
    {
        printf("%d ", node->successors[i]);
    }
    printf("\n");
    
    return OK;
}

err_code_t verificator(my_tree_t* tree, node_t* node, size_t recurs_level)
{
    assert(tree);
    assert(node);

    if (recurs_level > tree->size)
    {
        return ERROR_TREE_LOOPED;
    }
    
    for (size_t i = 0; i < node->successors.size(); i++)
    {
        int succ_id = node->successors[i];
        if (tree->id_to_node.find(succ_id) == tree->id_to_node.end())
        {
            printf("[ERROR] Successor %d not found in id_to_node\n", succ_id);
            return ERROR_PARENT_DONT_MATCH;
        }
    }
    
    return OK;
}


//==============================================================================

err_code_t parse_graph_from_file(my_tree_t* graph, const char* filename)
{
    assert(graph);
    assert(filename);

    FILE* file = fopen(filename, "r");
    if (!file)
    {
        printf("[ERROR] Не удалось открыть файл: %s\n", filename);
        return ERROR_FILE;
    }

    char line[1024];
    while (fgets(line, sizeof(line), file))
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        char* ptr = line;
        int current_id = (int)strtol(ptr, &ptr, 10);

        if (graph->id_to_node.find(current_id) == graph->id_to_node.end())
        {
            node_t* new_n = new_node(graph, current_id);
            graph->id_to_node[current_id] = new_n;
            graph->all_nodes.push_back(new_n);
            graph->size++;
        }
        node_t* current_node = graph->id_to_node[current_id];

        while (*ptr != '\0')
        {
            while (*ptr == ' ' || *ptr == '\t') ptr++;
            if (*ptr == '\0') break;

            int succ_id = (int)strtol(ptr, &ptr, 10);
            current_node->successors.push_back(succ_id);

            if (graph->id_to_node.find(succ_id) == graph->id_to_node.end())
            {
                node_t* new_n = new_node(graph, succ_id);
                graph->id_to_node[succ_id] = new_n;
                graph->all_nodes.push_back(new_n);
                graph->size++;
            }
            graph->id_to_node[succ_id]->predecessors.push_back(current_id);
        }
    }

    fclose(file);
    graph->root = graph->all_nodes.empty() ? NULL : graph->all_nodes[0];

    printf("[OK] Граф загружен из '%s'. Всего узлов: %zu\n", filename, graph->size);
    return OK;
}

err_code_t add_start_end_nodes(my_tree_t* graph)
{
    assert(graph);
    if (graph->size == 0) return ERROR_TREE_IS_NULL;

    node_t* start_node = new_node(graph, NODE_START);
    graph->id_to_node[NODE_START] = start_node;
    graph->all_nodes.push_back(start_node);
    graph->size++;

    node_t* end_node = new_node(graph, NODE_END);
    graph->id_to_node[NODE_END] = end_node;
    graph->all_nodes.push_back(end_node);
    graph->size++;

    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        if (n->data == NODE_START || n->data == NODE_END) continue;

        if (n->predecessors.empty())
        {
            n->predecessors.push_back(NODE_START);
            start_node->successors.push_back(n->data);
        }
        
        if (n->successors.empty())
        {
            n->successors.push_back(NODE_END);
            end_node->predecessors.push_back(n->data);
        }
    }

    graph->root = start_node;

    printf("[OK] Добавлены узлы START (%d) и END (%d). Итого узлов: %zu\n",
           NODE_START, NODE_END, graph->size);

    return OK;
}

enum NodeColor { WHITE = 0, GRAY = 1, BLACK = 2 };

static bool dfs_has_cycle(my_tree_t* graph, node_t* u, std::map<int, NodeColor>& color)
{
    color[u->data] = GRAY; // Белую красим в серый

    for (size_t i = 0; i < u->successors.size(); i++)
    {
        int succ_id = u->successors[i];
        node_t* v = graph->id_to_node[succ_id];

        if (color[v->data] == GRAY) // Если в потомках уже есть закрашенная серым, то цикл
        {
            return true;
        }
        if (color[v->data] == WHITE)
        {
            if (dfs_has_cycle(graph, v, color))
                return true;
        }
    }

    color[u->data] = BLACK;
    return false;
}

bool check_acyclic(my_tree_t* graph)
{
    assert(graph);
    std::map<int, NodeColor> color;

    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        color[graph->all_nodes[i]->data] = WHITE; // Изначально все белые
    }

    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* u = graph->all_nodes[i];
        if (color[u->data] == WHITE)
        {
            if (dfs_has_cycle(graph, u, color))
            {
                printf("[ERROR] Граф содержит цикл!\n");
                return false;
            }
        }
    }

    printf("[OK] Граф ациклический\n");
    return true;
}

static void topo_dfs(my_tree_t* graph, node_t* u, 
                     std::map<int, NodeColor>& color,
                     std::vector<int>& stack)
{
    assert(graph);
    assert(u);
    
    color[u->data] = GRAY;
    
    // Для детерминированности сортируем successors перед обходом
    std::vector<int> sorted_succ = u->successors;
    std::sort(sorted_succ.begin(), sorted_succ.end());
    
    for (size_t i = 0; i < sorted_succ.size(); i++)
    {
        int succ_id = sorted_succ[i];
        if (succ_id == NODE_START || succ_id == NODE_END) continue;
        
        node_t* v = graph->id_to_node[succ_id];
        if (color[v->data] == WHITE)
        {
            topo_dfs(graph, v, color, stack);
        }
    }
    
    color[u->data] = BLACK;
    stack.push_back(u->data);
}

err_code_t topological_sort(my_tree_t* graph, std::vector<int>& sorted_ids)
{
    assert(graph);
    sorted_ids.clear();
    
    std::map<int, NodeColor> color;
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        int id = graph->all_nodes[i]->data;
        if (id == NODE_START || id == NODE_END) continue;
        color[id] = WHITE;
    }
    
    std::vector<int> stack;
    
    // Сортируем узлы по ID для детерминированного запуска DFS
    std::vector<node_t*> sorted_nodes;
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        int id = graph->all_nodes[i]->data;
        if (id == NODE_START || id == NODE_END) continue;
        sorted_nodes.push_back(graph->all_nodes[i]);
    }
    std::sort(sorted_nodes.begin(), sorted_nodes.end(),
              [](node_t* a, node_t* b) { return a->data < b->data; });
    
    for (size_t i = 0; i < sorted_nodes.size(); i++)
    {
        if (color[sorted_nodes[i]->data] == WHITE)
        {
            topo_dfs(graph, sorted_nodes[i], color, stack);
        }
    }
    
    // Разворачиваем стек
    for (int i = (int)stack.size() - 1; i >= 0; i--)
    {
        sorted_ids.push_back(stack[i]);
    }
    
    printf("[OK] Топологический порядок (%zu узлов): ", sorted_ids.size());
    for (size_t i = 0; i < sorted_ids.size(); i++)
    {
        printf("%d ", sorted_ids[i]);
    }
    printf("\n");
    
    return OK;
}

err_code_t topological_sort_create_new(my_tree_t* graph, my_tree_t* result)
{
    assert(graph);
    assert(result);
    
    // 1. Получаем топологический порядок
    std::vector<int> sorted_ids;
    if (topological_sort(graph, sorted_ids) != OK)
        return ERROR_TREE_LOOPED;
    
    // 2. Собираем все исходные ID (кроме START/END) и сортируем их
    std::vector<int> original_ids;
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        int id = graph->all_nodes[i]->data;
        if (id != NODE_START && id != NODE_END)
            original_ids.push_back(id);
    }
    std::sort(original_ids.begin(), original_ids.end());
    
    printf("[INFO] Исходные ID (отсортированные): ");
    for (size_t i = 0; i < original_ids.size(); i++)
        printf("%d ", original_ids[i]);
    printf("\n");
    
    // 3. Создаём маппинг: узел в топ. порядке → новый ID из отсортированного списка
    std::map<int, int> old_to_new_id;
    for (size_t i = 0; i < sorted_ids.size(); i++)
    {
        old_to_new_id[sorted_ids[i]] = original_ids[i];
    }
    
    printf("[INFO] Маппинг: ");
    for (auto& kv : old_to_new_id)
        printf("%d→%d ", kv.first, kv.second);
    printf("\n");
    
    // 4. Инициализируем новое дерево
    tree_ctor(result);
    
    // 5. Создаём START
    node_t* start_node = new_node(result, NODE_START);
    result->id_to_node[NODE_START] = start_node;
    result->all_nodes.push_back(start_node);
    result->size++;
    
    // Копируем связи START
    node_t* old_start = graph->id_to_node[NODE_START];
    for (size_t i = 0; i < old_start->successors.size(); i++)
    {
        int succ_id = old_start->successors[i];
        if (succ_id == NODE_END)
            start_node->successors.push_back(NODE_END);
        else
            start_node->successors.push_back(old_to_new_id[succ_id]);
    }
    
    // 6. Создаём узлы в топологическом порядке с новыми ID
    for (size_t i = 0; i < sorted_ids.size(); i++)
    {
        int old_id = sorted_ids[i];
        int new_id = old_to_new_id[old_id];
        node_t* old_node = graph->id_to_node[old_id];
        
        node_t* new_node_ptr = new_node(result, new_id);
        
        // Копируем successors с новыми ID
        for (size_t j = 0; j < old_node->successors.size(); j++)
        {
            int succ_id = old_node->successors[j];
            if (succ_id == NODE_END)
                new_node_ptr->successors.push_back(NODE_END);
            else
                new_node_ptr->successors.push_back(old_to_new_id[succ_id]);
        }
        
        // Копируем predecessors с новыми ID
        for (size_t j = 0; j < old_node->predecessors.size(); j++)
        {
            int pred_id = old_node->predecessors[j];
            if (pred_id == NODE_START)
                new_node_ptr->predecessors.push_back(NODE_START);
            else
                new_node_ptr->predecessors.push_back(old_to_new_id[pred_id]);
        }
        
        result->id_to_node[new_id] = new_node_ptr;
        result->all_nodes.push_back(new_node_ptr);
        result->size++;
    }
    
    // 7. Создаём END
    node_t* end_node = new_node(result, NODE_END);
    result->id_to_node[NODE_END] = end_node;
    result->all_nodes.push_back(end_node);
    result->size++;
    
    // Копируем связи END
    node_t* old_end = graph->id_to_node[NODE_END];
    for (size_t i = 0; i < old_end->predecessors.size(); i++)
    {
        int pred_id = old_end->predecessors[i];
        if (pred_id == NODE_START)
            end_node->predecessors.push_back(NODE_START);
        else
            end_node->predecessors.push_back(old_to_new_id[pred_id]);
    }
    
    result->root = start_node;
    
    printf("[OK] Новое дерево создано. Узлов: %zu\n", result->size);
    printf("[CHECK] Порядок в result->all_nodes: ");
    for (size_t i = 0; i < result->all_nodes.size(); i++)
        printf("%d ", result->all_nodes[i]->data);
    printf("\n");
    
    return OK;
}

err_code_t build_dominator_tree(my_tree_t* graph, my_tree_t* result)
{
    assert(graph);
    assert(result);

    // graph должен быть топологически отсортирован:
    // all_nodes[0] = START, all_nodes[last] = END
    if (graph->all_nodes.empty()) return ERROR_TREE_IS_NULL;
    if (graph->all_nodes[0]->data != NODE_START)
    {
        printf("[ERROR] Первый узел не START. Make topological_sort + reorder\n");
        return ERROR_TREE_IS_NULL;
    }

    tree_ctor(result);

    // 1. Создаём узлы нового дерева (те же ID, в том же порядке)
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* old_n = graph->all_nodes[i];
        node_t* new_n = new_node(result, old_n->data);
        result->id_to_node[old_n->data] = new_n;
        result->all_nodes.push_back(new_n);
        result->size++;
    }
    result->root = result->id_to_node[NODE_START];

    // 2. Считаем dom множества (один проход слева направо)
    std::map<int, std::set<int>> dom;

    // dom[START] = {START}
    dom[NODE_START].insert(NODE_START);

    // Обрабатываем узлы в топологическом порядке (пропуская START — он уже готов)
    for (size_t i = 1; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        int id = n->data;

        std::set<int> new_dom;
        new_dom.insert(id);  // узел всегда доминирует сам себя

        if (!n->predecessors.empty())
        {
            bool first = true;
            std::set<int> intersection;

            for (size_t j = 0; j < n->predecessors.size(); j++)
            {
                int pred_id = n->predecessors[j];
                auto it = dom.find(pred_id);
                if (it == dom.end())
                {
                    printf("[WARN] Предшественник %d узла %d не имеет dom множества\n",
                           pred_id, id);
                    continue;
                }
                if (first)
                {
                    intersection = it->second;
                    first = false;
                }
                else
                {
                    std::set<int> tmp;
                    std::set_intersection(intersection.begin(), intersection.end(),
                                          it->second.begin(), it->second.end(),
                                          std::inserter(tmp, tmp.begin()));
                    intersection = tmp;
                }
            }

            if (!first)
            {
                for (int d : intersection) new_dom.insert(d);
            }
        }

        dom[id] = new_dom;
    }

    // 3. Находим idom и строим рёбра нового дерева
    // idom(n) = строгий доминатор (из dom[n]\{n}) с максимальным |dom|
    size_t edges_count = 0;
    for (size_t i = 1; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        int id = n->data;

        int best_idom = -999;
        size_t best_size = 0;

        for (int d : dom[id])
        {
            if (d == id) continue;  // строгий доминатор ≠ сам узел
            if (dom[d].size() > best_size)
            {
                best_size = dom[d].size();
                best_idom = d;
            }
        }

        if (best_idom != -999)
        {
            node_t* parent = result->id_to_node[best_idom];
            node_t* child  = result->id_to_node[id];
            parent->successors.push_back(id);
            child->predecessors.push_back(best_idom);
            edges_count++;
        }
    }

    printf("[OK] Дерево доминаторов построено. Узлов: %zu, рёбер: %zu\n",
           result->size, edges_count);

    // Для отладки: вывод dom множеств
    printf("[DEBUG] Dom множества:\n");
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        int id = graph->all_nodes[i]->data;
        printf("  dom[%d] = {", id);
        bool first = true;
        for (int d : dom[id])
        {
            if (!first) printf(", ");
            printf("%d", d);
            first = false;
        }
        printf("}\n");
    }

    return OK;
}

// Actually find dominators from END to START
err_code_t build_postdominator_tree(my_tree_t* graph, my_tree_t* result)
{
    assert(graph);
    assert(result);
    if (graph->all_nodes.empty()) return ERROR_TREE_IS_NULL;

     // ОТЛАДКА: выводим структуру графа
    printf("[DEBUG] Структура графа для постдоминаторов:\n");
    printf("[DEBUG] Порядок в all_nodes: ");
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
        printf("%d ", graph->all_nodes[i]->data);
    printf("\n");
    
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        printf("[DEBUG] Узел %d: successors = {", n->data);
        for (size_t j = 0; j < n->successors.size(); j++)
        {
            printf("%d", n->successors[j]);
            if (j + 1 < n->successors.size()) printf(", ");
        }
        printf("}\n");
    }

    // graph должен быть топологически отсортирован: [0]=START, [last]=END
    if (graph->all_nodes.back()->data != NODE_END)
    {
        printf("[ERROR] Последний узел не END. Сначала topological_sort + reorder\n");
        return ERROR_TREE_IS_NULL;
    }

    tree_ctor(result);

    // 1. Копируем узлы (те же ID)
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* old_n = graph->all_nodes[i];
        node_t* new_n = new_node(result, old_n->data);
        result->id_to_node[old_n->data] = new_n;
        result->all_nodes.push_back(new_n);
        result->size++;
    }
    // result->root = result->id_to_node[NODE_START];
    result->root = result->id_to_node[NODE_END];
    // 2. pdom: обход СПРАВА НАЛЕВО, пересечение по successors
    std::map<int, std::set<int>> pdom;
    pdom[NODE_END].insert(NODE_END);   // <-- именно pdom, не dom!

    for (int i = (int)graph->all_nodes.size() - 2; i >= 0; i--)
    {
        node_t* n = graph->all_nodes[i];
        int id = n->data;

        std::set<int> new_pdom;
        new_pdom.insert(id);

        if (!n->successors.empty())
        {
            bool first = true;
            std::set<int> intersection;

            for (size_t j = 0; j < n->successors.size(); j++)
            {
                int succ_id = n->successors[j];   // <-- successors, НЕ predecessors
                auto it = pdom.find(succ_id);
                if (it == pdom.end()) continue;

                if (first) { intersection = it->second; first = false; }
                else
                {
                    std::set<int> tmp;
                    std::set_intersection(intersection.begin(), intersection.end(),
                                          it->second.begin(), it->second.end(),
                                          std::inserter(tmp, tmp.begin()));
                    intersection = tmp;
                }
            }
            if (!first)
                for (int d : intersection) new_pdom.insert(d);
        }
        pdom[id] = new_pdom;
    }

    // 3. ipdom = строгий постдоминатор с максимальным |pdom|
    size_t edges_count = 0;
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        int id = n->data;
        if (id == NODE_END) continue;   // у END нет ipdom

        int best_ipdom = -999;
        size_t best_size = 0;
        for (int d : pdom[id])
        {
            if (d == id) continue;
            if (pdom[d].size() > best_size)
            {
                best_size = pdom[d].size();
                best_ipdom = d;
            }
        }

        if (best_ipdom != -999)
        {
            result->id_to_node[best_ipdom]->successors.push_back(id);
            result->id_to_node[id]->predecessors.push_back(best_ipdom);
            edges_count++;
        }
    }

    printf("[OK] Дерево постдоминаторов. Узлов: %zu, рёбер: %zu\n",
           result->size, edges_count);

    // Отладка: сверь pdom множества с таблицей выше
    printf("[DEBUG] Pdom множества:\n");
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        int id = graph->all_nodes[i]->data;
        printf("  pdom[%d] = {", id);
        bool first = true;
        for (int d : pdom[id]) { if (!first) printf(", "); printf("%d", d); first = false; }
        printf("}\n");
    }

    return OK;
}