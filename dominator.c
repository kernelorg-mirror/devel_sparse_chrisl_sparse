/*
 * Dominator - walk the CFG, construct dominator tree.
 *
 * Copyright (C) 2017 Christopher Li
 */

#include "dominator.h"
#include "flow.h"

int dominator_valid = 0;

static void postorder_walk(struct basic_block *b, int generation, struct basic_block_list **po, int *nr)
{
	struct basic_block *child;

	b->generation = generation;
	FOR_EACH_PTR(b->children, child) {
		if (child->generation != generation && child->ep)
			postorder_walk(child, generation, po, nr);
	} END_FOR_EACH_PTR(child);
	add_bb(po, b);
	b->nr = --*nr;
	b->idom = NULL;
	if (b->df)
		free_ptr_list(&b->df);
}

static struct basic_block* intersect(struct basic_block *b1, struct basic_block *b2)
{
	while (b1 != b2) {
		/*
		 * In the paper the nodes are numbered by post visit order.
		 * The entry point has the largest number.
		 *
		 * In this implementation the node number are order in
		 * the REVERSE post visit order. E.g. The entry point
		 * has the smallest node number. There for the compare
		 * is inverted here as well.
		 */
		while (b1->nr > b2->nr) {
			b1 = b1->idom;
		}
		while (b2->nr > b1->nr) {
			b2 = b2->idom;
		}
	}
	return b1;
}

/*
 * A Simple, Fast Dominance Algorithm
 * Keith D. Cooper, Timothy J. Harvey, and Ken Kennedy
 */
static void compute_dominator(struct basic_block *root, struct basic_block_list *po)
{
	struct basic_block *b;
	int changed;
	unsigned long generation = bb_generation;

	root->idom = root;
	do {
		changed = 0;
		/* reverse postorder except root */
		FOR_EACH_PTR_REVERSE(po, b) {
			struct basic_block *new_idom = NULL;
			struct basic_block *p;
			new_idom = NULL;
			FOR_EACH_PTR(b->parents, p) {
				/* skip unprocessed or not reachable node */
				if (!p->idom || p->generation != generation)
					continue;

				if (!new_idom) {
					new_idom = p;
					continue;
				}
				new_idom = intersect(p, new_idom);
			} END_FOR_EACH_PTR(p);
			if (b->idom != new_idom) {
				b->idom = new_idom;
				changed = 1;
			}
		} END_FOR_EACH_PTR_REVERSE(b);
	} while (changed);
	root->idom = NULL;
}

static int test_dominace(struct basic_block *begin, struct basic_block *end)
{
	if (!begin->idom)
		return 1;	/* begin is root */
	while (begin != end) {
		struct basic_block *idom = end->idom;
		if (!idom)
			return 0;	/* end reach to root */
		end = idom;
	}
	return 1;
}

static void add_new_bb(struct basic_block_list **list, struct basic_block *new_bb)
{
	struct basic_block *b;
	FOR_EACH_PTR(*list, b) {
		if (b == new_bb)
			return;
	} END_FOR_EACH_PTR(b);
	add_bb(list, new_bb);
}


static void compute_dominace_frontier(struct basic_block *root, struct basic_block_list *po)
{
	struct basic_block *b;
	FOR_EACH_PTR(po, b) {
		struct basic_block *idom = b->idom;
		struct basic_block *y, *w;

		/* This loop compute DF_local(b) */
		FOR_EACH_PTR(b->children, y) {
			if (y->idom != b)
				add_new_bb(&b->df, y);
		} END_FOR_EACH_PTR(y);

		/* This loop compute b branch part of DF_up(idom) */
		FOR_EACH_PTR(b->df, w) {
			if (idom == w || !test_dominace(idom, w))
				add_new_bb(&idom->df, w);
		} END_FOR_EACH_PTR(w);
	} END_FOR_EACH_PTR(b);
}

void find_dominace_frontier(struct entrypoint *ep)
{
	struct basic_block_list *po = NULL;
	struct basic_block *root = ep->entry->bb;
	int nr = bb_list_size(ep->bbs);

	dominator_valid = 1;
	postorder_walk(root, ++bb_generation, &po, &nr);
	ep->nr = root->nr;

	/* last entry is root */
	delete_last_basic_block(&po);

	/* return if just one root node */
	if (!po)
		return;

	compute_dominator(root, po);
	compute_dominace_frontier(root, po);

	free_ptr_list(&po);
}

