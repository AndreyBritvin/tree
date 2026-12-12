#include "my_tree.h"
#include <stdlib.h>
#include "my_log.h"
#include <time.h>

int main(int argc, char** argv)
{
    enable_logging("tree_dump/dump.html");

    const char* input_file = "./graphs_input/first_test.txt";
    if (argc >= 2)
    {
        input_file = argv[1];
    }

    INIT_TREE(test_tree);

    if (parse_graph_from_file(&test_tree, input_file) != OK)
    {
        printf("[FATAL] Ошибка парсинга файла.\n");
        tree_dtor(&test_tree);
        disable_logging();
        return 1;
    }

    add_start_end_nodes(&test_tree);
    
    bool is_dag = check_acyclic(&test_tree);
    
    if (!is_dag)
    {
        printf("[WARN] Граф содержит циклы.\n");
    }

    dump_graph_to_dot(&test_tree, "./tree_dump/graph_step1_2_3.dot", "Initial Graph with START/END");

    my_tree_t sorted_tree;
    if (topological_sort_create_new(&test_tree, &sorted_tree) != OK)
    {
        printf("[FATAL] Ошибка топологической сортировки\n");
        tree_dtor(&test_tree);
        tree_dtor(&sorted_tree);
        disable_logging();
        return 1;
    }

    dump_graph_to_dot(&sorted_tree, "./tree_dump/graph_step4.dot", "SortedGraph");
    
    my_tree_t dom_tree;
    if (build_dominator_tree(&sorted_tree, &dom_tree) != OK)
    {
        printf("[FATAL] Ошибка построения дерева доминаторов\n");
        tree_dtor(&dom_tree);
        tree_dtor(&test_tree);
        tree_dtor(&sorted_tree);
        disable_logging();
        return 1;
    }

    dump_graph_to_dot(&dom_tree, "./tree_dump/graph_step5_dom.dot", "Dominator Tree");
    tree_dtor(&dom_tree);

    my_tree_t pdom_tree;
    if (build_postdominator_tree(&sorted_tree, &pdom_tree) != OK)
    {
        printf("[FATAL] Ошибка построения дерева постдоминаторов\n");
        tree_dtor(&pdom_tree);
        tree_dtor(&test_tree);
        tree_dtor(&sorted_tree);
        disable_logging();
        return 1;
    }
    dump_graph_to_dot(&pdom_tree, "./tree_dump/graph_step6_pdom.dot", "Post-Dominator Tree");
    tree_dtor(&pdom_tree);


    tree_dtor(&test_tree);
    tree_dtor(&sorted_tree);


    disable_logging();

    return 0;
}
