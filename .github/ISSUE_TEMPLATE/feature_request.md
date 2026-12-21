name: Feature request
description: Suggest a new capability or improvement for AlStack.
title: "Feature: "
labels: ["enhancement"]
assignees: []
body:
  - type: textarea
    id: problem
    attributes:
      label: Problem or use case
      description: Describe what you are trying to do and what is currently missing or limiting you.
    validations:
      required: true
  - type: textarea
    id: proposal
    attributes:
      label: Requested behavior
      description: Describe what you would like AlStack to support from your application's point of view.
    validations:
      required: true
  - type: textarea
    id: example
    attributes:
      label: Example usage (optional)
      description: If helpful, share a short XAML, C++, or C# snippet showing how you would expect to use it.
  - type: textarea
    id: alternatives
    attributes:
      label: Workarounds or alternatives (optional)
      description: Mention any workarounds you have tried or why existing options do not fit.
  - type: textarea
    id: additional-context
    attributes:
      label: Additional context