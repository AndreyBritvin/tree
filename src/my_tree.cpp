#include "my_tree.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "my_log.h"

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
