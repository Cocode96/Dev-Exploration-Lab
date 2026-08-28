# WB-OIT depth_mode baseline result

- Rows: 544
- Class counts: {'0': 261, '1': 283}
- Split strategy: grouped
- Split details: {'total_groups': 285, 'train_groups': 228, 'test_groups': 57, 'shared_groups': 0}
- Dummy balanced accuracy: 0.5000
- Logistic balanced accuracy: 0.4761
- Balanced accuracy improvement: -0.0239
- Logistic macro F1: 0.4751
- Logistic ROC-AUC: 0.4643

## Cross-validation on training split

- accuracy: 0.5373 +/- 0.0470
- balanced_accuracy: 0.5379 +/- 0.0469
- f1_macro: 0.5345 +/- 0.0477
- roc_auc: 0.6208 +/- 0.0515

This baseline reproduces existing author choices. It does not prove that the
predicted mode is visually optimal.
Category labels are filename heuristics.
Numeric-suffix grouping is a naming heuristic, not an explicit effect ID.
