# WB-OIT depth_mode baseline result

- Rows: 544
- Class counts: {'0': 261, '1': 283}
- Split strategy: stratified
- Split details: {'stratified_by': 'depth_mode'}
- Dummy balanced accuracy: 0.5000
- Logistic balanced accuracy: 0.6130
- Balanced accuracy improvement: +0.1130
- Logistic macro F1: 0.6131
- Logistic ROC-AUC: 0.6552

## Cross-validation on training split

- accuracy: 0.5448 +/- 0.0268
- balanced_accuracy: 0.5438 +/- 0.0273
- f1_macro: 0.5424 +/- 0.0261
- roc_auc: 0.6036 +/- 0.0655

This baseline reproduces existing author choices. It does not prove that the
predicted mode is visually optimal.
Category labels are filename heuristics.
Related preset variants may occur in both train and test splits.
