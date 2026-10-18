# Checkpoints after training divergence

A non-finite training loss aborts the shared training driver. The CLI reports
an error and exits unsuccessfully; the GUI reports a training error and a batch
marks that training task as failed. Evaluation and the final checkpoint save
are skipped, preserving the periodic checkpoint already on disk. No checkpoint
is written from the state in which the non-finite loss was detected.

Positive infinite PSNR alone is permitted: a zero mean squared image error has
infinite PSNR. A very large but finite RGB loss retains its warning-only
behavior, and does not disable detection of a later non-finite loss.

This protects existing checkpoints after detection; it does not fix the
numerical cause or roll back the optimizer. Loss readback is asynchronous, so
the reported loss can trail the current engine state by one step. A checkpoint
saved at that boundary is not guaranteed finite or visually good. Retaining
multiple checkpoints (`save_only_latest_checkpoint=false`) provides earlier
candidates to inspect. With that setting, `save_full_checkpoint=true` is also
needed if the periodic checkpoints must support optimizer resume.

Partition merging still discovers saved runs; a preserved checkpoint can be
used for an explicit salvage merge, but a failed training task is not proof
that its saved model is suitable. Inspect the checkpoint before accepting it.

`train_loss_test` covers finite losses, non-finite losses, diagnostic counters,
positive infinite PSNR, and exception propagation without requiring a GPU.
