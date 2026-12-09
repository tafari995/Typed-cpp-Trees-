#ifndef TREECLASS_H
#define TREECLASS_H
#include "Node.h"
#include "SetHelpers.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

template <class T>
using PtrSetVector = std::vector<PtrSet<T>>;

template <class T>
struct AncestorSaver
{
  Node<T>** lineage;
  size_t gen_counter;
};

template <class T>
class TreeClass
{
  private:
    std::unordered_map< Node<T>*, PtrSet<T>, NodePtrHash<T> > tree;
    PtrSet<T> family;  
    Node<T>* root;
    PtrSet<T> empty;
  public:
    TreeClass(Node<T>* n1);
    PtrSet<T>& get_full_family();
    const PtrSet<T>& get_ch(Node<T>* n) const;
    const bool is_parent(Node<T>* n) const;
    void insert_parent(Node<T>* new_parent);
    void insert_child(Node<T>* parent, Node<T>* baby);
    void abort_child(Node<T>* parent, Node<T>* baby);
    void abort_parent(Node<T>* parent);
    bool is_tree_still();
    int tree_search(Node<T>* lost_node);
    PtrSetVector<T> foliate_to(Node<T>* lost_node);
    AncestorSaver<T> get_ancestry(Node<T>* lost_node);
    void rotate_to(Node<T>* lost_node);
};


template <class T>
TreeClass<T>::TreeClass(Node<T>* n1)
{
  empty = {};
  root = n1;
  family = { root };
  tree[root] = {}; /* by definition, trees are nonempty and have one parent! */
};


template <class T>
PtrSet<T>& TreeClass<T>::get_full_family()
{
  for(const auto& kv : tree){
    const PtrSet<T>& v = kv.second;
    family.insert(kv.first);
    family.insert(v.begin(),v.end());
  }
  return family;
};


template <class T>
const PtrSet<T>& TreeClass<T>::get_ch(Node<T>* n) const
{
  auto it = tree.find(n);
  if( it == tree.end() ){
    return empty;
  }
  else{
    return it->second;
  }
};


template <class T>
const bool TreeClass<T>::is_parent(Node<T>* n) const
{
  bool is_parent = false;
  auto it = tree.find(n);
  if( it == tree.end() ){
    return is_parent;
  }
  return !is_parent; 
}


template <class T>
void TreeClass<T>::insert_parent(Node<T>* new_parent)
{
  family.insert(new_parent);
  tree[new_parent] = {};
};


template <class T>
void TreeClass<T>::insert_child(Node<T>* parent, Node<T>* baby)
{
  family.insert(baby);
  PtrSet<T>& children = tree[parent];
  children.insert(baby);
};


template <class T>
void TreeClass<T>::abort_child(Node<T>* parent, Node<T>* baby)
{
  tree[parent].erase(baby);
};


template <class T>
void TreeClass<T>::abort_parent(Node<T>* parent)
{
  if( parent != root ){
    family.erase(parent);
    tree.erase(parent);
  }
  else {
    cout << "sorry, can't abort parent; she's the root!" << endl;
  } 
};



template <class T>
bool TreeClass<T>::is_tree_still()
{
  bool is_tree = true;
  PtrSet<T>  nodes_accounted_for = { root };

  for(const auto& p : tree){
    for(const auto& q : tree){
      const Node<T>* p_k=p.first;
      const Node<T>* q_k=q.first;
      if( (p_k != q_k) && !is_disjoint(p.second,q.second) ){
        cout << "oh no, my child sets overlap!" << endl;
        is_tree = false;
      }
    }    
  }

  for(const auto& kv : tree){
    const PtrSet<T>& kids = kv.second;
    union_rep1(nodes_accounted_for, kids);
  }
  
  if(nodes_accounted_for != family){
    cout << "oh no, there are nodes in the family which are unaccounted for!" << endl;
    is_tree = false;
  }
  return is_tree;
}


template <class T>
int TreeClass<T>::tree_search(Node<T>* lost_node)
{
  PtrSet<T> current_depth = { root };
  int j = 0;
  while(j< family.size()){
    PtrSet<T> next_depth = {};
    if( current_depth.find(lost_node) != current_depth.end() ){
      cout << "We found the node we sought, with ( "; 
      lost_node -> node_print(); 
      cout << " ) at depth " << j << endl;
      return j;
    }
    else{
      for(const auto& n : current_depth){
        union_rep1(next_depth, get_ch(n));
      } 
    }
    current_depth = next_depth;
    j+=1;
  }
  return -1;
}


/*
12.06.2026 fixed by Claude
*/
template <class T>
PtrSetVector<T> TreeClass<T>::foliate_to(Node<T>* lost_node)
{
  PtrSetVector<T> levels;
  levels.reserve( tree.size() );

  PtrSet<T> current = { root };
  bool found = false;

  while( !current.empty() ){
    if( current.find(lost_node) != current.end() ){
      found = true;
      break;
    }
    levels.push_back(current);
    PtrSet<T> next;
    for(Node<T>* n : current){
      union_rep1(next, get_ch(n));
    }
    current = std::move(next);
  }

  if( !found ){
    levels.clear();         
  }
  levels.shrink_to_fit();     // release the unused reserved slots
  return levels;
}


/*
12.06.2026 fixed by Claude
*/
template <class T>
AncestorSaver<T> TreeClass<T>::get_ancestry(Node<T>* lost_node)
{
  const PtrSetVector<T> levels = foliate_to(lost_node);

  if( lost_node != root && levels.empty() ){
    return AncestorSaver<T>{ nullptr, 0 };      
  }

  size_t cap = levels.size() + 1;
  Node<T>** lineage = new Node<T>*[cap]();      // () zero-initializes
  size_t anc_count = 0;
  lineage[0] = lost_node;

  for(auto dset = levels.rbegin(); dset != levels.rend(); ++dset){
    for(Node<T>* x : *dset){                    
      if( get_ch(x).count(lineage[anc_count]) ){
        lineage[++anc_count] = x;
        break;
      }
    }
  }
  return AncestorSaver<T>{ lineage, anc_count + 1 };
}



template <class T>
void TreeClass<T>::rotate_to(Node<T>* lost_node)
{
  if( !is_parent(lost_node) ){
    insert_parent(lost_node);
  }
  AncestorSaver<T> ancestry = get_ancestry(lost_node);
  Node<T>**& lineage = ancestry.lineage;
  for(size_t j=0; j+1<ancestry.gen_counter; j++){
    cout << "changing the parent of " << endl;
    lineage[j+1] -> node_print(); 
    cout << endl;
    abort_child(lineage[j+1],lineage[j]);
    insert_child(lineage[j],lineage[j+1]);
  }
  delete[] ancestry.lineage;
  cout << "assigning the new root node! \n" << endl;
  root = lost_node;
}


#endif // TREECLASS_H

/*  Remember, if you instantiate a variable
of type variant, and the value happens to be an int (for example), 
the type of that variable is STILL 'variant' with the given options.
If you check whether its type is int, the answer is no!

*/

/*
slightly broken, removed by Taf 12.6
template <class T>
PtrSetVector<T> TreeClass<T>::foliate_to(Node<T>* lost_node)
{
  PtrSetVector<T>* tree_foliation = new PtrSetVector<T>();
  
  size_t fam_size = family.size();
  tree_foliation -> reserve( fam_size );
  
  PtrSet<T> current_depth = { root };
  int j = 0;
  
  while( j < fam_size ){
    PtrSet<T> next_depth = {};
    if( current_depth.find(lost_node) != current_depth.end() ){
      cout << "foliation between root and ( ";
      lost_node -> node_print(); 
      cout << " ) formed :)" << endl;
      break;
    }
    else{
      for(const auto& n : current_depth){
        union_rep1(next_depth, get_ch(n)); //unclear how this will respond to heap allocation, union_rep1 may need edits
      }
      tree_foliation -> push_back(next_depth); 
    }
    current_depth = std::move(next_depth);
    j+=1;
  }
  return *tree_foliation;
}
*/

/*
slightly broken, removed by Taf 12.6
template <class T>
AncestorSaver<T> TreeClass<T>::get_ancestry(Node<T>* lost_node)
{
  cout << "beginning of ancestry collection function" << endl;
  PtrSetVector<T> tree_foliation = foliate_to(lost_node);
  
  size_t lineage_size = tree_foliation.size()+1;
  Node<T>** lineage = new Node<T>*[lineage_size];
  
  AncestorSaver<T> ancestry = AncestorSaver<T>{lineage,lineage_size};
  
  int anc_count = 0;
  ancestry.lineage[anc_count] = lost_node;
  
  for(typename std::vector<PtrSet<T>>::reverse_iterator dset = tree_foliation.rbegin(); dset != tree_foliation.rend(); ++dset){
    cout << "iterating through the foliation backwards.." << endl;
    PtrSet<T> real_set = *dset;
    cout << "dereferenced dset!" << endl;
    for( auto x = real_set.begin(); x != real_set.end(); x++ ){
      assert( anc_count+1 < ancestry.gen_counter );
      cout << "now iterating through the level sets in the foliation" << endl;
      const PtrSet<T>& kids = get_ch(*x);
      if( kids.find(ancestry.lineage[anc_count]) != kids.end() ){
        anc_count+=1;
        ancestry.lineage[anc_count] = *x;
        break;
      }
    }
  }
  
  
  return ancestry;  
  
}
*/