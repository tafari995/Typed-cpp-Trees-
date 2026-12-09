#include "Node.h"
#include "SetHelpers.h"
#include "TreeClass.h"
using namespace std;



int main(){
  int an_int = 5;
  string a_str = "buttercup";
  Node<int> v(an_int);
  Node<std::string> w(a_str);
  v.node_print();
  cout << "\n";
  w.node_print();
  cout << "\n";
  
  int another_int = -7;
  Node<int> v_2(another_int);

  Node<int>* p = &v;
  TreeClass treeobj(p);
  Node<int>* p_2 = &v_2;

  Node<int> v_3(-1);
  Node<int>* p_3 = &v_3;
  
  treeobj.insert_child(p,p_2);
  treeobj.insert_child(p,p_3);
  PtrSet<int> allnodes = treeobj.get_full_family();
  
  cout << "List of all the nodes in my tree!" << endl;
  for(const auto& n : allnodes){
    cout << "\n" << endl;
    n -> node_print();
  }
  
  cout << "\n";
  cout << std::boolalpha << treeobj.is_tree_still() << endl;
  cout << treeobj.tree_search(p_3) << "\n";

  std::vector<PtrSet<int>> partial_foliation = treeobj.foliate_to(p_3);
  /*
  AncestorSaver<int> ancestry_p3 = treeobj.get_ancestry(p_3);
  for(int j=0;j<ancestry_p3.gen_counter;j++){
    ancestry_p3.lineage[j] -> node_print();
    cout << endl;
  }
  */
  
  treeobj.rotate_to(p_3);
  return 0;
}